// AkaiParser.cpp
// Akai S1000 / S3000 binary format parser and serialiser.
//
// Byte offsets are from:
//   https://lsnl.jp/~ohsaki/software/akaitools/S3000-format.html
//   Cross-referenced against akaiutil source (GPL)
//
// All multi-byte integers in the Akai format are LITTLE-ENDIAN unless noted.

#include "AkaiParser.h"
#include <cstring>
#include <algorithm>
#include <sstream>

// ─────────────────────────────────────────────────────────────
// S3000 SAMPLE HEADER — byte map (150 bytes)
// ─────────────────────────────────────────────────────────────
//
//  0x00         header ID (3 = S3000)
//  0x01         bandwidth (0=20kHz, 1=10kHz)
//  0x02         original pitch (24–127, MIDI note)
//  0x03–0x0E    name (12 bytes, Akai-encoded)
//  0x0F         playback mode (0–3)
//  0x10–0x11    tuning (S16LE cents, -9999 to +9999)
//  0x12         number of active loops
//  0x13         unknown / padding
//  0x14–0x17    total sample frames (U32LE)
//  0x18–0x1B    play start address (U32LE)
//  0x1C–0x1F    play end address (U32LE)
//  0x20–0x5F    8 loop points × 8 bytes each:
//               [0-3] loop start (U32LE)
//               [4-7] loop end   (U32LE)   ← length in some versions
//  0x60–0x6F    8 × S16LE loop times (-1=infinite, 0+ = count)
//  0x70–0x71    sample rate (U16LE, e.g. 44100)
//  0x72         bit depth (16)
//  0x73         channels (1=mono, 2=stereo S3000)
//  0x74–0x7F    stereo partner name (12 bytes, Akai-encoded; zero if mono)
//
// TOTAL HEADER: 0x80 bytes (128)
// PCM data follows immediately at offset 0x80

static constexpr size_t S3000_SAMPLE_HEADER_SIZE  = 0x80;    // 128 bytes
static constexpr size_t S3000_PROGRAM_HEADER_SIZE = 0x60;    // 96 bytes (before keygroups)
static constexpr size_t S3000_KEYGROUP_SIZE        = 0x98;    // 152 bytes per keygroup
static constexpr size_t S3000_VELZONE_SIZE         = 0x18;    // 24 bytes per velocity zone

// ─────────────────────────────────────────────────────────────
// Generation detection
// ─────────────────────────────────────────────────────────────

AkaiSamplerGeneration AkaiParser::detectGeneration(const std::vector<uint8_t>& raw)
{
    if (raw.empty()) return AkaiSamplerGeneration::S3000;
    return (raw[0] == 1) ? AkaiSamplerGeneration::S1000 : AkaiSamplerGeneration::S3000;
}

// ─────────────────────────────────────────────────────────────
// Parse sample header
// ─────────────────────────────────────────────────────────────

bool AkaiParser::parseSample(const std::vector<uint8_t>& raw, AkaiSampleHeader& out)
{
    if (raw.size() < S3000_SAMPLE_HEADER_SIZE) {
        log("[Parser] Sample too small: " + std::to_string(raw.size()) + " bytes");
        return false;
    }

    const uint8_t* d = raw.data();

    out.generation = (d[0x00] == 1)
                   ? AkaiSamplerGeneration::S1000
                   : AkaiSamplerGeneration::S3000;

    out.bandwidth      = d[0x01];
    out.originalPitch  = d[0x02];
    out.name           = AkaiSamplerConnection::decodeAkaiName(d + 0x03, 12);
    out.playbackMode   = static_cast<AkaiPlaybackMode>(d[0x0F] & 0x03);

    // Tuning: signed 16-bit LE, in cents
    int16_t rawTuning  = readS16LE(d + 0x10);
    out.pitchSemitones = static_cast<int8_t>(rawTuning / 100);
    out.pitchCents     = static_cast<int8_t>(rawTuning % 100);

    out.activeLoopCount = d[0x12];
    out.totalSamples    = readU32LE(d + 0x14);
    out.playStartSample = readU32LE(d + 0x18);
    out.playEndSample   = readU32LE(d + 0x1C);

    // Loop points: 8 × 8 bytes at 0x20
    for (int i = 0; i < 8; i++) {
        const uint8_t* lp = d + 0x20 + i * 8;
        out.loopPoints[i].startSample   = readU32LE(lp);
        out.loopPoints[i].lengthSamples = readU32LE(lp + 4);
        out.loopPoints[i].isActive      = (i < out.activeLoopCount);
    }

    // Loop times: 8 × S16LE at 0x60
    for (int i = 0; i < 8; i++) {
        out.loopPoints[i].loopTime = readS16LE(d + 0x60 + i * 2);
    }

    // Sample rate, bit depth, channels (S3000 only)
    if (out.generation == AkaiSamplerGeneration::S3000 && raw.size() > 0x73) {
        out.sampleRate = readU16LE(d + 0x70);
        out.bitDepth   = d[0x72];
        out.isStereo   = (d[0x73] == 2);

        if (out.isStereo && raw.size() > 0x7F)
            out.stereoPartnerName = AkaiSamplerConnection::decodeAkaiName(d + 0x74, 12);
    } else {
        // S1000 default: 44100 Hz, 16-bit, mono
        out.sampleRate = 44100;
        out.bitDepth   = 16;
        out.isStereo   = false;
    }

    // Defensive clamp
    if (out.sampleRate == 0) out.sampleRate = 44100;

    log("[Parser] Sample '" + out.name + "': "
        + std::to_string(out.totalSamples) + " frames @ "
        + std::to_string(out.sampleRate) + "Hz, "
        + out.originalPitchName()
        + (out.isStereo ? " [stereo]" : " [mono]"));

    return true;
}

// ─────────────────────────────────────────────────────────────
// Parse program header + keygroups
// ─────────────────────────────────────────────────────────────
//
// S3000 PROGRAM HEADER byte map (96 bytes before first keygroup):
//
//  0x00         header ID (0xF0 = S3000)
//  0x01         MIDI program number (0–127)
//  0x02–0x0D    name (12 bytes, Akai-encoded)
//  0x0E         MIDI channel (0–15, 0xFF=omni)
//  0x0F         polyphony (1–32)
//  0x10         priority (0=low, 1=normal, 2=high, 3=hold)
//  0x11         play range low  (MIDI note)
//  0x12         play range high (MIDI note)
//  0x13         octave shift (-2 to +2, stored as 2+val)
//  0x14         semi shift  (-12 to +12, stored as 12+val)
//  0x15         fine shift  (-50 to +50, stored as 50+val)
//  0x16         output bus (0=stereo, 1–8=individual)
//  0x17         stereo level (0–99)
//  0x18         pan (-50 to +50, stored as 50+val)
//  0x19         effect bus send (0–99)
//  0x1A         pitch bend up   (semitones, 0–12)
//  0x1B         pitch bend down (semitones, 0–12)
//  0x1C         key group xfade (bool)
//  0x1D         note stealing (0=oldest, 1=quietest)
//  0x1E         mono mode (bool)
//  0x1F         portamento on (bool)
//  0x20         portamento time (0–99)
//  0x21         portamento mode (false=rate, true=time)
//  0x22         number of keygroups (1–99)
//  0x23–0x5F    LFO1 (see parseLFO), filter (see parseFilter)
//  ... (layout continues — keygroups follow at byte 0x60)

bool AkaiParser::parseProgram(const std::vector<uint8_t>& raw, AkaiProgram& out)
{
    if (raw.size() < S3000_PROGRAM_HEADER_SIZE) {
        log("[Parser] Program buffer too small: " + std::to_string(raw.size()));
        return false;
    }

    const uint8_t* d = raw.data();

    uint8_t id = d[0x00];
    if (id == 0xF0)
        out.generation = AkaiSamplerGeneration::S3000;
    else if (id == 0x70)
        out.generation = AkaiSamplerGeneration::S1000;
    else {
        log("[Parser] Unrecognised program header ID: 0x"
            + [&]{ std::ostringstream o; o << std::hex << (int)id; return o.str(); }());
        return false;
    }

    out.midiProgramNumber = d[0x01];
    out.name              = AkaiSamplerConnection::decodeAkaiName(d + 0x02, 12);
    out.midiChannel       = d[0x0E];
    out.polyphony         = d[0x0F];
    out.priority          = static_cast<AkaiPriority>(d[0x10] & 0x03);
    out.playRangeLow      = d[0x11];
    out.playRangeHigh     = d[0x12];

    // Offset-encoded signed values
    out.octaveShift       = static_cast<int8_t>(d[0x13]) - 2;
    out.semiShift         = static_cast<int8_t>(d[0x14]) - 12;
    out.fineShift         = static_cast<int8_t>(d[0x15]) - 50;

    out.outputBus         = static_cast<AkaiOutputBus>(d[0x16] & 0x0F);
    out.stereoLevel       = d[0x17];
    out.pan               = static_cast<int8_t>(d[0x18]) - 50;
    out.effectBusSend     = d[0x19];
    out.pitchBendUp       = d[0x1A];
    out.pitchBendDown     = d[0x1B];
    out.keygroupXFade     = (d[0x1C] != 0);
    out.noteStealing      = static_cast<AkaiNoteStealing>(d[0x1D] & 0x01);
    out.monoMode          = (d[0x1E] != 0);
    out.portamentoOn      = (d[0x1F] != 0);
    out.portamentoTime    = d[0x20];
    out.portamentoMode    = (d[0x21] != 0);

    uint8_t numKeygroups  = d[0x22];

    // Parse LFO1 at 0x23 (17 bytes)
    if (raw.size() > 0x23 + 17)
        parseLFO(d + 0x23, out.lfo1);

    // Parse LFO2 at 0x34 (17 bytes)
    if (raw.size() > 0x34 + 17)
        parseLFO(d + 0x34, out.lfo2);

    // Parse filter at 0x45 (7 bytes)
    if (raw.size() > 0x45 + 7)
        parseFilter(d + 0x45, out.filter);

    log("[Parser] Program '" + out.name + "': "
        + std::to_string(numKeygroups) + " keygroup(s), "
        + "MIDI ch " + std::to_string(out.midiChannel));

    // ── Parse keygroups ───────────────────────────────────────

    out.keygroups.clear();
    out.keygroups.reserve(numKeygroups);

    size_t kgOffset = S3000_PROGRAM_HEADER_SIZE;

    for (uint8_t kg = 0; kg < numKeygroups; kg++) {
        if (kgOffset + S3000_KEYGROUP_SIZE > raw.size()) {
            log("[Parser] Truncated: only " + std::to_string(out.keygroups.size())
                + "/" + std::to_string(numKeygroups) + " keygroups readable");
            break;
        }

        AkaiKeygroup keygroup;
        if (parseKeygroup(d + kgOffset, S3000_KEYGROUP_SIZE, keygroup))
            out.keygroups.push_back(keygroup);

        kgOffset += S3000_KEYGROUP_SIZE;
    }

    return true; // success — zero keygroups is valid (empty/template program)
}

// ─────────────────────────────────────────────────────────────
// Parse keygroup
// ─────────────────────────────────────────────────────────────
//
// S3000 KEYGROUP byte map (152 bytes):
//
//  0x00         header marker (0x51 = 'Q', keygroup identifier)
//  0x01         key range low  (MIDI note)
//  0x02         key range high (MIDI note)
//  0x03         tune cents (-50 to +50, stored as 50+val)
//  0x04         filter frequency (0–99)
//  0x05         filter resonance (0–99)
//  0x06         number of velocity zones (1–4)
//  0x07         mute group (0=none, 1–32)
//  0x08–0x1F    envelope 1 (amplitude) — 24 bytes
//  0x20–0x37    envelope 2 (filter/mod)
//  0x38–0x5F    4 × velocity zones (24 bytes each)
//  0x60–0x97    further zone data / per-zone envelopes (S3000 extension)

bool AkaiParser::parseKeygroup(const uint8_t* d, size_t len, AkaiKeygroup& out)
{
    if (len < S3000_KEYGROUP_SIZE) return false;

    // Verify keygroup marker
    if (d[0x00] != 0x51) {
        log("[Parser] Missing keygroup marker (expected 0x51, got 0x"
            + [&]{ std::ostringstream o; o << std::hex << (int)d[0x00]; return o.str(); }() + ")");
        // Don't hard-fail — some S1000 programs omit the marker
    }

    out.keyLow    = d[0x01];
    out.keyHigh   = d[0x02];
    out.muteGroup = d[0x07];

    uint8_t numZones = std::min<uint8_t>(d[0x06], 4);
    out.activeZoneCount = numZones;

    // Envelopes
    if (len > 0x20)
        parseEnvelope(d + 0x08, out.envelope1);
    if (len > 0x38)
        parseEnvelope(d + 0x20, out.envelope2);

    // Filter (from envelope area or dedicated bytes — layout varies)
    out.filter.frequency = d[0x04];
    out.filter.resonance = d[0x05];

    // Velocity zones: 24 bytes each starting at 0x38
    for (uint8_t z = 0; z < 4; z++) {
        out.velocityZones[z] = AkaiVelocityZone{};
        if (z < numZones && len > 0x38 + z * S3000_VELZONE_SIZE)
            parseVelocityZone(d + 0x38 + z * S3000_VELZONE_SIZE, out.velocityZones[z]);
    }

    return true;
}

// ─────────────────────────────────────────────────────────────
// Parse velocity zone
// ─────────────────────────────────────────────────────────────
//
// S3000 VELOCITY ZONE byte map (24 bytes):
//
//  0x00–0x0B    sample name (12 bytes, Akai-encoded)
//  0x0C         velocity low  (0–127)
//  0x0D         velocity high (0–127)
//  0x0E         tune semitones (-24 to +24, stored as 24+val)
//  0x0F         tune cents     (-99 to +99, stored as 99+val)
//  0x10         loudness (0–99)
//  0x11         pan    (-50 to +50, stored as 50+val)
//  0x12         output offset (0–8)
//  0x13         playback mode (0–3)
//  0x14         pitch tracking (0=track, 1=constant)
//  0x15–0x17    reserved

bool AkaiParser::parseVelocityZone(const uint8_t* d, AkaiVelocityZone& out)
{
    out.sampleName      = AkaiSamplerConnection::decodeAkaiName(d, 12);
    out.velocityLow     = d[0x0C];
    out.velocityHigh    = d[0x0D];
    out.tuningSemitones = static_cast<int8_t>(d[0x0E]) - 24;
    out.tuningCents     = static_cast<int8_t>(d[0x0F]) - 99;
    out.loudness        = d[0x10];
    out.pan             = static_cast<int8_t>(d[0x11]) - 50;
    out.outputOffset    = static_cast<AkaiOutputBus>(d[0x12] & 0x0F);
    out.playback        = static_cast<AkaiPlaybackMode>(d[0x13] & 0x03);
    out.pitchTrack      = static_cast<AkaiPitchTrack>(d[0x14] & 0x01);
    return true;
}

// ─────────────────────────────────────────────────────────────
// Parse envelope
// ─────────────────────────────────────────────────────────────
//
// ENVELOPE byte map (24 bytes):
//  0x00  attack  (0–99)
//  0x01  decay   (0–99)
//  0x02  sustain (0–99)
//  0x03  release (0–99)
//  0x04  velocity → attack  (-50 to +50, stored as 50+val)
//  0x05  velocity → release (-50 to +50)
//  0x06  off-velocity → release
//  0x07  key → attack (0–99)
//  0x08  attack hold (bool)
//  0x09–0x17  reserved / template data

bool AkaiParser::parseEnvelope(const uint8_t* d, AkaiEnvelope& out)
{
    out.attack              = d[0x00];
    out.decay               = d[0x01];
    out.sustain             = d[0x02];
    out.release             = d[0x03];
    out.velocityAttack      = static_cast<int8_t>(d[0x04]) - 50;
    out.velocityRelease     = static_cast<int8_t>(d[0x05]) - 50;
    out.offVelocityRelease  = static_cast<int8_t>(d[0x06]) - 50;
    out.keyAttack           = d[0x07];
    out.attackHold          = (d[0x08] != 0);
    return true;
}

// ─────────────────────────────────────────────────────────────
// Parse LFO (17 bytes)
// ─────────────────────────────────────────────────────────────
//
//  0x00  speed (0–99)
//  0x01  depth (0–99)
//  0x02  delay (0–99)
//  0x03  waveform (0–5)
//  0x04  speed mod source
//  0x05  depth mod source
//  0x06  delay mod source
//  0x07  vel → depth (0–99)
//  0x08  wheel → depth (0–99)
//  0x09  pressure → depth (0–99)
//  0x0A  pitch depth (0–99)
//  0x0B  retrigger (bool)
//  0x0C  desync (bool)
//  0x0D–0x10 reserved

bool AkaiParser::parseLFO(const uint8_t* d, AkaiLFO& out)
{
    out.speed              = d[0x00];
    out.depth              = d[0x01];
    out.delay              = d[0x02];
    out.waveform           = static_cast<AkaiLFOWaveform>(d[0x03] & 0x07);
    out.speedMod           = static_cast<AkaiModSource>(d[0x04] & 0x0F);
    out.depthMod           = static_cast<AkaiModSource>(d[0x05] & 0x0F);
    out.delayMod           = static_cast<AkaiModSource>(d[0x06] & 0x0F);
    out.velToDepth         = d[0x07];
    out.wheelToDepth       = d[0x08];
    out.pressureToDepth    = d[0x09];
    out.pitchDepth         = d[0x0A];
    out.retrigger          = (d[0x0B] != 0);
    out.deSync             = (d[0x0C] != 0);
    return true;
}

// ─────────────────────────────────────────────────────────────
// Parse filter (7 bytes)
// ─────────────────────────────────────────────────────────────
//
//  0x00  frequency (0–99)
//  0x01  resonance (0–99)
//  0x02  velocity mod (-99 to +99, stored as 99+val)
//  0x03  pressure mod (-99 to +99)
//  0x04  envelope mod (-99 to +99)
//  0x05  key mod (-99 to +99)
//  0x06  type (0=LP, 1=BP, 2=HP)

bool AkaiParser::parseFilter(const uint8_t* d, AkaiFilter& out)
{
    out.frequency    = d[0x00];
    out.resonance    = d[0x01];
    out.velocityMod  = static_cast<int8_t>(d[0x02]) - 99;
    out.pressureMod  = static_cast<int8_t>(d[0x03]) - 99;
    out.envMod       = static_cast<int8_t>(d[0x04]) - 99;
    out.keyMod       = static_cast<int8_t>(d[0x05]) - 99;
    out.type         = static_cast<AkaiFilterType>(d[0x06] & 0x03);
    return true;
}

// ─────────────────────────────────────────────────────────────
// PCM extraction
// ─────────────────────────────────────────────────────────────

bool AkaiParser::extractPCM(const std::vector<uint8_t>& raw,
                              const AkaiSampleHeader&      header,
                              std::vector<int16_t>&         outPCM)
{
    (void)header;   // reserved for future bit-depth / format selection

    if (raw.size() < S3000_SAMPLE_HEADER_SIZE) {
        log("[Parser] Buffer too small to extract PCM");
        return false;
    }

    const size_t pcmByteOffset = S3000_SAMPLE_HEADER_SIZE;
    const size_t pcmByteCount  = raw.size() - pcmByteOffset;
    const size_t numSamples    = pcmByteCount / 2;

    outPCM.resize(numSamples);

    const uint8_t* src = raw.data() + pcmByteOffset;
    for (size_t i = 0; i < numSamples; i++) {
        // S3000 samples are 16-bit little-endian signed PCM
        outPCM[i] = static_cast<int16_t>(src[i * 2] | (src[i * 2 + 1] << 8));
    }

    log("[Parser] Extracted " + std::to_string(numSamples)
        + " PCM samples (" + std::to_string(pcmByteCount) + " bytes)");

    return true;
}

// ─────────────────────────────────────────────────────────────
// WAV write
// ─────────────────────────────────────────────────────────────

bool AkaiParser::writeWAV(const std::vector<int16_t>& pcm,
                            uint32_t                     sampleRate,
                            uint8_t                      numChannels,
                            std::vector<uint8_t>&         outWAV)
{
    const uint32_t dataBytes   = static_cast<uint32_t>(pcm.size()) * 2;
    const uint32_t chunkSize   = 36 + dataBytes;
    const uint16_t blockAlign  = numChannels * 2;
    const uint32_t byteRate    = sampleRate * blockAlign;

    outWAV.resize(44 + dataBytes, 0);
    uint8_t* p = outWAV.data();

    // RIFF header
    std::memcpy(p,      "RIFF", 4);  writeU32LE(p + 4, chunkSize);
    std::memcpy(p + 8,  "WAVE", 4);

    // fmt  chunk
    std::memcpy(p + 12, "fmt ", 4);
    writeU32LE (p + 16, 16);                              // chunk size
    writeU16LE (p + 20, 1);                               // PCM format
    writeU16LE (p + 22, numChannels);
    writeU32LE (p + 24, sampleRate);
    writeU32LE (p + 28, byteRate);
    writeU16LE (p + 32, blockAlign);
    writeU16LE (p + 34, 16);                              // bits per sample

    // data chunk
    std::memcpy(p + 36, "data", 4);
    writeU32LE (p + 40, dataBytes);

    // Sample data (little-endian)
    uint8_t* dst = p + 44;
    for (size_t i = 0; i < pcm.size(); i++) {
        writeS16LE(dst + i * 2, pcm[i]);
    }

    log("[WAV] Written: " + std::to_string(numChannels) + "ch "
        + std::to_string(sampleRate) + "Hz, "
        + std::to_string(pcm.size()) + " frames");

    return true;
}

// ─────────────────────────────────────────────────────────────
// WAV read
// ─────────────────────────────────────────────────────────────

bool AkaiParser::readWAV(const std::vector<uint8_t>& wavData,
                          std::vector<int16_t>&        outPCM,
                          uint32_t&                    outSampleRate,
                          uint8_t&                     outNumChannels)
{
    if (wavData.size() < 44) {
        log("[WAV] File too small");
        return false;
    }

    const uint8_t* d = wavData.data();

    if (std::memcmp(d, "RIFF", 4) != 0 || std::memcmp(d + 8, "WAVE", 4) != 0) {
        log("[WAV] Not a valid RIFF/WAVE file");
        return false;
    }

    uint16_t format      = readU16LE(d + 20);
    outNumChannels        = static_cast<uint8_t>(readU16LE(d + 22));
    outSampleRate         = readU32LE(d + 24);
    uint16_t bitsPerSample = readU16LE(d + 34);

    if (format != 1) {
        log("[WAV] Only PCM (format 1) is supported, got format " + std::to_string(format));
        return false;
    }

    if (bitsPerSample != 16) {
        log("[WAV] Only 16-bit samples are supported, got " + std::to_string(bitsPerSample));
        return false;
    }

    // Find the data chunk (scan past fmt chunk in case there are extra chunks)
    size_t pos = 12;
    size_t dataOffset = 0;
    uint32_t dataSize  = 0;

    while (pos + 8 <= wavData.size()) {
        uint32_t chunkSize = readU32LE(d + pos + 4);
        if (std::memcmp(d + pos, "data", 4) == 0) {
            dataOffset = pos + 8;
            dataSize   = chunkSize;
            break;
        }
        pos += 8 + chunkSize;
        if (chunkSize & 1) pos++; // RIFF chunks are word-aligned
    }

    if (dataOffset == 0) {
        log("[WAV] No data chunk found");
        return false;
    }

    size_t numSamples = dataSize / 2;
    outPCM.resize(numSamples);

    const uint8_t* src = d + dataOffset;
    for (size_t i = 0; i < numSamples; i++) {
        outPCM[i] = static_cast<int16_t>(src[i * 2] | (src[i * 2 + 1] << 8));
    }

    log("[WAV] Read: " + std::to_string(outNumChannels) + "ch "
        + std::to_string(outSampleRate) + "Hz, "
        + std::to_string(numSamples) + " frames");

    return true;
}

// ─────────────────────────────────────────────────────────────
// Build Akai sample file from WAV
// ─────────────────────────────────────────────────────────────

bool AkaiParser::buildAkaiSampleFromWAV(const std::vector<uint8_t>& wavData,
                                         const std::string&           name,
                                         uint8_t                      originalPitch,
                                         std::vector<uint8_t>&         outRaw)
{
    std::vector<int16_t> pcm;
    uint32_t sampleRate;
    uint8_t  numChannels;

    if (!readWAV(wavData, pcm, sampleRate, numChannels))
        return false;

    // Build header
    outRaw.assign(S3000_SAMPLE_HEADER_SIZE, 0);
    uint8_t* h = outRaw.data();

    h[0x00] = 0x03;  // S3000 header ID
    h[0x01] = 0x00;  // 20kHz bandwidth
    h[0x02] = originalPitch;

    AkaiSamplerConnection::encodeAkaiName(name, h + 0x03, 12);

    h[0x0F] = 0x00;  // Loop in release

    // Tuning: 0 cents (no offset)
    writeS16LE(h + 0x10, 0);

    h[0x12] = 0x01;  // 1 loop point active

    uint32_t totalFrames = static_cast<uint32_t>(pcm.size()) / numChannels;
    writeU32LE(h + 0x14, totalFrames);
    writeU32LE(h + 0x18, 0);                  // play start = 0
    writeU32LE(h + 0x1C, totalFrames - 1);    // play end   = last frame

    // Default loop: full sample
    writeU32LE(h + 0x20, 0);                  // loop start
    writeU32LE(h + 0x24, totalFrames - 1);    // loop end / length

    // Loop time: -1 (infinite)
    writeS16LE(h + 0x60, -1);

    // Sample metadata
    writeU16LE(h + 0x70, static_cast<uint16_t>(sampleRate));
    h[0x72] = 16;
    h[0x73] = numChannels;

    // Append PCM
    const size_t pcmBytes = pcm.size() * 2;
    outRaw.resize(S3000_SAMPLE_HEADER_SIZE + pcmBytes);
    uint8_t* dst = outRaw.data() + S3000_SAMPLE_HEADER_SIZE;
    for (size_t i = 0; i < pcm.size(); i++)
        writeS16LE(dst + i * 2, pcm[i]);

    log("[Builder] Built Akai sample '" + name + "': "
        + std::to_string(totalFrames) + " frames, "
        + std::to_string(outRaw.size()) + " total bytes");

    return true;
}

// ─────────────────────────────────────────────────────────────
// Serialise sample → raw bytes
// ─────────────────────────────────────────────────────────────

bool AkaiParser::serialiseSample(const AkaiSampleHeader& h,
                                  std::vector<uint8_t>&   out)
{
    // Header only — PCM must be appended by caller
    out.assign(S3000_SAMPLE_HEADER_SIZE, 0);
    uint8_t* d = out.data();

    d[0x00] = (h.generation == AkaiSamplerGeneration::S1000) ? 0x01 : 0x03;
    d[0x01] = h.bandwidth;
    d[0x02] = h.originalPitch;

    AkaiSamplerConnection::encodeAkaiName(h.name, d + 0x03, 12);

    d[0x0F] = static_cast<uint8_t>(h.playbackMode);

    int16_t tuningCents = static_cast<int16_t>(h.pitchSemitones * 100 + h.pitchCents);
    writeS16LE(d + 0x10, tuningCents);

    d[0x12] = h.activeLoopCount;
    writeU32LE(d + 0x14, h.totalSamples);
    writeU32LE(d + 0x18, h.playStartSample);
    writeU32LE(d + 0x1C, h.playEndSample);

    for (int i = 0; i < 8; i++) {
        uint8_t* lp = d + 0x20 + i * 8;
        writeU32LE(lp,     h.loopPoints[i].startSample);
        writeU32LE(lp + 4, h.loopPoints[i].lengthSamples);
        writeS16LE(d + 0x60 + i * 2, h.loopPoints[i].loopTime);
    }

    writeU16LE(d + 0x70, h.sampleRate);
    d[0x72] = h.bitDepth;
    d[0x73] = h.isStereo ? 2 : 1;

    if (h.isStereo)
        AkaiSamplerConnection::encodeAkaiName(h.stereoPartnerName, d + 0x74, 12);

    return true;
}

// ─────────────────────────────────────────────────────────────
// Serialise program → raw bytes (stub — keygroup serialisation TBD)
// ─────────────────────────────────────────────────────────────

bool AkaiParser::serialiseProgram(const AkaiProgram&    prog,
                                   std::vector<uint8_t>& out)
{
    size_t totalSize = S3000_PROGRAM_HEADER_SIZE
                     + prog.keygroups.size() * S3000_KEYGROUP_SIZE;
    out.assign(totalSize, 0);

    uint8_t* d = out.data();

    d[0x00] = (prog.generation == AkaiSamplerGeneration::S1000) ? 0x70 : 0xF0;
    d[0x01] = prog.midiProgramNumber;

    AkaiSamplerConnection::encodeAkaiName(prog.name, d + 0x02, 12);

    d[0x0E] = prog.midiChannel;
    d[0x0F] = prog.polyphony;
    d[0x10] = static_cast<uint8_t>(prog.priority);
    d[0x11] = prog.playRangeLow;
    d[0x12] = prog.playRangeHigh;

    d[0x13] = static_cast<uint8_t>(prog.octaveShift + 2);
    d[0x14] = static_cast<uint8_t>(prog.semiShift   + 12);
    d[0x15] = static_cast<uint8_t>(prog.fineShift   + 50);

    d[0x16] = static_cast<uint8_t>(prog.outputBus);
    d[0x17] = prog.stereoLevel;
    d[0x18] = static_cast<uint8_t>(prog.pan + 50);
    d[0x19] = prog.effectBusSend;
    d[0x1A] = prog.pitchBendUp;
    d[0x1B] = prog.pitchBendDown;
    d[0x1C] = prog.keygroupXFade ? 1 : 0;
    d[0x1D] = static_cast<uint8_t>(prog.noteStealing);
    d[0x1E] = prog.monoMode ? 1 : 0;
    d[0x1F] = prog.portamentoOn ? 1 : 0;
    d[0x20] = prog.portamentoTime;
    d[0x21] = prog.portamentoMode ? 1 : 0;
    d[0x22] = static_cast<uint8_t>(prog.keygroups.size());

    // Keygroup serialisation: TODO — implement serialiseKeygroup()
    log("[Parser] serialiseProgram: keygroup write not yet implemented");

    return true;
}
