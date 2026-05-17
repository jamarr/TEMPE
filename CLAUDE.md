# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this project is

TEMPE is a Windows VST3 plugin and standalone app for editing Akai S-series samplers (S2000, S3000XL, S3200XL, CD3000XL) over a physical SCSI connection. It replaces the abandoned TEMPE II software (Windows 95/98). The repo also contains `S3000XL_Control.maxpat` — a separate, complete Max for Live MIDI Effect that sends SysEx in real time; treat it as read-only.

## Build commands

**Prerequisites:** JUCE 8 (local path), CMake 3.22+, MSVC 2019+ (Windows SDK required for SCSI layer), run terminal as Administrator for hardware access.

```cmd
# Configure (from repo root). Quote the entire -D argument if JUCE path has spaces.
cmake -S . -B build "-DJUCE_PATH=C:/Users/jamar/Documents/juce-8.0.12-windows (1)/JUCE"

# Build all targets
cmake --build build --config Release

# Run unit tests (no hardware, no JUCE needed — compiles and runs standalone)
build\Release\tempe_tests.exe

# Build and run tests in one step (GCC/Linux/CI — cross-platform, no JUCE)
g++ -std=c++17 -I src/layers/1_scsi -I src/layers/2_sampler -I src/layers/3_structs -I src/layers/4_parser \
    src/layers/4_parser/AkaiParserTests.cpp src/layers/4_parser/AkaiParser.cpp \
    src/layers/1_scsi/AkaiSamplerConnection.cpp src/layers/1_scsi/ScsiPassthrough.cpp \
    -o tempe_tests && ./tempe_tests
```

There is no linter configured. MSVC warnings are enabled via `juce::recommended_warning_flags`.

## Architecture: 5-layer stack

Each layer includes only layers below it. Never add upward includes.

```
Layer 5  src/ui/                   TempeAudioProcessor + TempeEditor (JUCE)
Layer 4  src/layers/4_parser/      AkaiParser — binary ↔ struct, WAV I/O
Layer 3  src/layers/3_structs/     AkaiStructs.h — header-only data model (no OS deps)
Layer 2  src/layers/2_sampler/     AkaiSamplerConnection.h — device interface
Layer 1  src/layers/1_scsi/        ScsiPassthrough + AkaiSamplerConnection impl
```

**Layer 1** (`ScsiPassthrough.cpp`) wraps `IOCTL_SCSI_PASS_THROUGH_DIRECT` inside `#ifdef _WIN32`. Non-Windows stubs at the bottom of the file allow all other layers and the test runner to link on any platform — they always return failure. `AkaiSamplerConnection.cpp` lives in `1_scsi/` but its header is in `2_sampler/`; both directories must be on the include path.

**Layer 3** (`AkaiStructs.h`) is the source of truth for all data shapes. When the Akai binary format disagrees with this file, fix the parser (Layer 4), not the structs.

**Layer 4** (`AkaiParser`) owns all byte-offset knowledge. Every offset is documented inline with the source spec URL. The byte map comments at the top of `AkaiParser.cpp` are the authoritative reference — keep them in sync when offsets change.

**Layer 5** (`TempeAudioProcessor`) runs all SCSI I/O on a `juce::ThreadPool` (single thread). Results come back to the editor via `juce::MessageManager::callAsync`. Never call SCSI methods from the message thread directly.

## Key data-format facts

- **Akai name encoding**: 12 bytes, each byte is a 6-bit index into a 64-char table (`AKAI_CHARS[]` in `AkaiSamplerConnection.cpp`). Code 0 = space (not null terminator). Decode all 12 bytes then trim trailing spaces.
- **Octave convention**: MIDI note 24 = C0, MIDI note 36 = C1, etc. (Akai-native, not General MIDI standard where C4 = MIDI 60). `AkaiNoteUtil::midiNoteToName` in `AkaiStructs.h` implements this.
- **All integers are little-endian** unless specifically noted otherwise in a comment.
- **Program file header byte 0**: `0xF0` = S3000 program, `0x70` = S1000 program. Sample header byte 0: `0x03` = S3000, `0x01` = S1000.
- **Keygroup marker**: byte 0 of each keygroup block should be `0x51`; S1000 programs may omit it.
- **FAT chain walking** in `AkaiSamplerConnection` currently uses a contiguous-block assumption — real hardware may require following the FAT. This is flagged as a known gap.
- **Vendor SCSI commands** (`readMemorySnapshot`, opcode `0xC0` sub-commands) are stubs based on community reverse engineering. Validate against hardware with a SCSI bus analyser before shipping.

## Test harness

`AkaiParserTests.cpp` is self-contained — no external framework, no hardware, no JUCE. Tests register at static-init time via the `TEST(name)` macro. All test data is built from synthetic byte buffers in the anonymous namespace at the top of the file. When adding tests, follow the `makeXxxBuffer()` pattern to keep fixtures in one place.

## What is not yet implemented

- `TempeEditor` Program Editor and Wave Editor panels are wired to the data model but have no write-back / upload path yet.
- `uploadFile` in `AkaiSamplerConnection` has a TODO for FAT block allocation.
- EB16 effects editor (struct defined in `AkaiStructs.h`, no parser).
- Multi mode (struct defined, no parser).
- `readMemorySnapshot` vendor commands need hardware validation.
- macOS/Linux SCSI (deferred; IOKit hook point would be `ScsiPassthrough.cpp`).
