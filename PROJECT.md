# TEMPE VST — Akai S-series SCSI Editor

A modern VST3 plugin and standalone desktop application for editing Akai S2000/S3000XL/S3200XL/CD3000XL samplers over SCSI. Built on JUCE, replacing the abandoned TEMPE II software (Windows 95/98).

**Status:** v0.1 (May 2026)  
**Target Platform:** Windows 11, Adaptec 29320LPE PCIe SCSI card

## Project Structure

```
tempe-vst/
├── src/
│   ├── layers/
│   │   ├── 1_scsi/              # Layer 1: Windows SCSI passthrough
│   │   │   ├── ScsiPassthrough.h
│   │   │   └── ScsiPassthrough.cpp
│   │   ├── 2_sampler/           # Layer 2: Akai device I/O
│   │   │   ├── AkaiSamplerConnection.h
│   │   │   └── AkaiSamplerConnection.cpp
│   │   ├── 3_structs/           # Layer 3: Data model (header-only)
│   │   │   └── AkaiStructs.h
│   │   └── 4_parser/            # Layer 4: Binary parsing & WAV I/O
│   │       ├── AkaiParser.h
│   │       └── AkaiParser.cpp
│   └── ui/                      # Layer 5: JUCE UI (pending)
│       ├── TempeAudioProcessor.h
│       ├── TempeAudioProcessor.cpp
│       ├── TempeEditor.h
│       └── TempeEditor.cpp
├── include/tempe/                # Public headers
├── tests/
│   └── AkaiParserTests.cpp      # 17 hardware-free unit tests
├── build/                       # CMake output (git-ignored)
├── docs/                        # Architecture & protocol docs
├── scripts/                     # Build & deployment scripts
├── README.md                    # S3000XL Max for Live device (legacy)
└── PROJECT.md                   # This file
```

## Architecture (5-Layer Stack)

Each layer has a single responsibility and communicates with the layer below through a C++ interface.

| Layer | Component | Purpose |
|-------|-----------|---------|
| **5** | `TempeAudioProcessor` + `TempeEditor` | DAW plugin lifecycle, UI rendering |
| **4** | `AkaiParser` | Binary parsing, serialization, WAV I/O |
| **3** | `AkaiStructs.h` | Pure C++ data model (programs, keygroups, samples, envelopes) |
| **2** | `AkaiSamplerConnection` | Device discovery, filesystem, block I/O |
| **1** | `ScsiPassthrough` | Windows DeviceIoControl, raw SCSI CDB execution |

**Design principle:** Strictly one-directional. Higher layers call lower layers; lower layers never include higher-layer headers. Layer 3 has no OS or SCSI dependencies.

## Hardware Support

- Akai S2000 (SCSI ID 6)
- Akai S3000XL (SCSI ID 6) — primary development target
- Akai S3200XL (SCSI ID 6)
- Akai CD3000XL (SCSI ID 6)

**Requirements:**
- Adaptec 29320LPE PCIe SCSI card (Windows 7 64-bit signed driver)
- VHDCI-68 to DB25 cable to sampler
- Administrator privileges (SCSI IOCTLs)
- Sampler powered on and fully booted before PC SCSI enumeration

## Implementation Status

### Complete & Tested ✓
- `ScsiPassthrough` — Windows IOCTL wrapper, tested
- `AkaiSamplerConnection` — device enumeration, filesystem navigation
- `AkaiStructs.h` — all data models (samples, programs, keygroups, envelopes)
- `AkaiParser` — binary parsing + WAV pipeline (both directions)
- Unit tests — 17 hardware-free tests in `AkaiParserTests.cpp`

### Pending
- `TempeAudioProcessor` — JUCE plugin wrapper (lifecycle, parameter state)
- `TempeEditor` — UI layer (Sampler Explorer, Program Editor, Keyspan view, Wave Editor)

### Needs Hardware Validation
- Vendor command layout (opcode 0xC0 sub-commands for live RAM access)
- FAT chain walking (current: contiguous-block assumption)
- Disk info block format (partition table offsets)
- S1000 byte-map differences

### Deferred
- EB16 effects editor
- Multi mode (struct defined, no parser)
- macOS / Linux SCSI support (current: Windows-only)
- MIDI SysEx fallback (alternative to SCSI for read-only mode)

## Building

### Prerequisites
- C++17 compiler (MSVC 2019+ or GCC/Clang)
- JUCE 7.x
- CMake 3.16+

### Commands
```bash
# Clone and configure
git clone https://github.com/your-org/tempe-vst.git
cd tempe-vst
mkdir build && cd build
cmake ..

# Build
cmake --build . --config Release

# Run unit tests (no hardware needed)
./akai_tests
```

## Testing

Unit tests require no SCSI hardware or external dependencies:

```bash
cd src/layers/4_parser
g++ -std=c++17 AkaiParserTests.cpp AkaiParser.cpp AkaiSamplerConnection.cpp -o akai_tests
./akai_tests
```

Test coverage includes:
- Name encoding/decoding (round-trip)
- Sample header parsing (all fields, loop points, generation detection)
- PCM extraction and WAV round-trip
- Program header parsing with keygroups
- Note name utilities (MIDI note ↔ string)

## Contributing

- Keep layers isolated: test lower layers standalone
- Document binary format assumptions inline (byte offsets, endianness)
- Use smart quotes (`&#x2019;`, `&#x201C;`) in comments for professionalism
- Do not commit binary test files; use generated fixtures

## Resources

- [Akai S2800/S3000/S3200 SysEx Extensions spec](docs/)
- [S3000 Operator's Manual, Appendix 6](docs/)
- SCSI T10 specifications
- JUCE Plugin Framework docs

## License

TBD — currently portfolio/educational.
