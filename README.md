# TEMPE

A Windows VST3 plugin and standalone app for editing Akai S-series samplers (S2000, S3000XL, S3200XL, CD3000XL) over a physical SCSI connection. TEMPE replaces the abandoned MESA II software (Windows 95/98 era) with a modern, DAW-hostable interface.

> **Hardware required:** Adaptec 29320LPE PCIe SCSI card + VHDCI-68 to DB25 cable.  
> **Run as Administrator** — SCSI IOCTLs require elevation.

---

## Features

- Browse the sampler's disk filesystem (partitions → volumes → files) without leaving your DAW
- Load and inspect S1000/S3000 programs and keygroups
- Export samples directly as WAV files
- Zero audio I/O — TEMPE is a hardware editor utility, not an audio processor
- 16-point test suite that runs without hardware attached

## Requirements

| Requirement | Version |
|---|---|
| Windows | 10 or 11 (x64) |
| JUCE | 8.x |
| CMake | 3.22+ |
| Compiler | MSVC 2019+ |
| SCSI card | Adaptec 29320LPE (with Windows 10/11 driver) |

## Building

```cmd
:: Configure — quote the -D arg if your JUCE path contains spaces
cmake -S . -B build "-DJUCE_PATH=C:/path/to/juce-8.x/JUCE"

:: Build all targets (VST3 + Standalone + test runner)
cmake --build build --config Release

:: Run unit tests — no hardware or JUCE needed
build\Release\tempe_tests.exe
```

The VST3 bundle lands at:

```
build\TEMPE_artefacts\Release\VST3\TEMPE.vst3
```

Copy that folder to `C:\Program Files\Common Files\VST3\` and rescan in your DAW.

## Project Structure

```
src/
  layers/
    1_scsi/        ScsiPassthrough — Windows IOCTL wrapper
    2_sampler/     AkaiSamplerConnection — device I/O & filesystem
    3_structs/     AkaiStructs.h — header-only data model
    4_parser/      AkaiParser — binary <-> struct, WAV I/O
  ui/
    TempeAudioProcessor — JUCE plugin host, SCSI on background thread
    TempeEditor         — tabbed UI (Connection / Explorer / Program / Wave)
```

Each layer only includes layers below it. No upward dependencies.

## Supported Samplers

- Akai S2000
- Akai S3000XL *(primary dev target)*
- Akai S3200XL
- Akai CD3000XL

## Status

| Area | Status |
|---|---|
| SCSI passthrough (Windows) | Working |
| Device enumeration | Working |
| Filesystem navigation | Working |
| Program parsing (S1000 + S3000) | Working |
| Sample parsing + WAV export | Working |
| Program Editor UI | Display only (no write-back yet) |
| Wave Editor UI | Display only |
| FAT chain walking | Contiguous-block assumption (known gap) |
| Vendor SCSI commands | Stub — needs hardware validation |
| EB16 effects editor | Not started |
| Multi mode | Not started |
| macOS / Linux | Not planned |

## License

TBD — currently portfolio / educational use.
