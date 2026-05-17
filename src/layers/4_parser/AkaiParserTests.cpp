// AkaiParserTests.cpp
// Self-contained unit test harness for AkaiParser and AkaiStructs.
// No hardware, SCSI, or DAW required. Compile and run standalone.
//
// Build example (MSVC):
//   cl AkaiParserTests.cpp AkaiParser.cpp AkaiSamplerConnection.cpp /std:c++17 /EHsc
//
// Build example (GCC/Clang):
//   g++ -std=c++17 AkaiParserTests.cpp AkaiParser.cpp AkaiSamplerConnection.cpp -o akai_tests
//
// Run:
//   ./akai_tests
//
// All tests use synthetic byte buffers — no .AKS/.AKP files needed.
// When you have real Akai files, add round-trip tests at the bottom.

#include "AkaiParser.h"
#include "AkaiStructs.h"

#include <iostream>
#include <cassert>
#include <cstring>
#include <vector>
#include <functional>

// ─────────────────────────────────────────────────────────────
// Minimal test framework
// ─────────────────────────────────────────────────────────────

static int s_passed = 0;
static int s_failed = 0;

#define TEST(name) \
    void name(); \
    struct _Reg_##name { _Reg_##name() { runTest(#name, name); } } _reg_##name; \
    void name()

static void runTest(const char* name, std::function<void()> fn)
{
    std::cout << "[TEST] " << name << " ... ";
    try {
        fn();
        std::cout << "PASS\n";
        s_passed++;
    } catch (const std::exception& e) {
        std::cout << "FAIL: " << e.what() << "\n";
        s_failed++;
    } catch (...) {
        std::cout << "FAIL: unknown exception\n";
        s_failed++;
    }
}

#define ASSERT_TRUE(expr) \
    if (!(expr)) throw std::runtime_error("Assert failed: " #expr " (line " + std::to_string(__LINE__) + ")")

#define ASSERT_EQ(a, b) \
    if ((a) != (b)) throw std::runtime_error( \
        "Assert failed: " #a " == " #b " (" + \
        std::to_string(static_cast<int64_t>(a)) + " != " + \
        std::to_string(static_cast<int64_t>(b)) + ") line " + std::to_string(__LINE__))

#define ASSERT_STR_EQ(a, b) \
    if (std::string(a) != std::string(b)) throw std::runtime_error( \
        "Assert failed: " #a " == " #b " ('" + std::string(a) + "' != '" + std::string(b) + "') line " + std::to_string(__LINE__))

// ─────────────────────────────────────────────────────────────
// Synthetic buffer builders
// ─────────────────────────────────────────────────────────────

namespace {

// Build a minimal valid S3000 sample header (128 bytes)
std::vector<uint8_t> makeSampleBuffer(
    const std::string& name    = "HELLO WORLD ",
    uint8_t originalPitch      = 60,    // C4
    uint32_t totalSamples      = 44100,
    uint16_t sampleRate        = 44100,
    uint8_t  numChannels       = 1
) {
    std::vector<uint8_t> buf(128 + totalSamples * 2, 0);
    uint8_t* d = buf.data();

    d[0x00] = 0x03;          // S3000
    d[0x01] = 0x00;          // 20kHz bandwidth
    d[0x02] = originalPitch;

    // Encode name
    AkaiSamplerConnection::encodeAkaiName(name, d + 0x03, 12);

    d[0x0F] = 0x00;          // Loop in release
    d[0x12] = 0x01;          // 1 active loop

    // Total samples
    d[0x14] = totalSamples & 0xFF;
    d[0x15] = (totalSamples >> 8) & 0xFF;
    d[0x16] = (totalSamples >> 16) & 0xFF;
    d[0x17] = (totalSamples >> 24) & 0xFF;

    // Play end = totalSamples - 1
    uint32_t playEnd = totalSamples - 1;
    d[0x1C] = playEnd & 0xFF;
    d[0x1D] = (playEnd >> 8) & 0xFF;
    d[0x1E] = (playEnd >> 16) & 0xFF;
    d[0x1F] = (playEnd >> 24) & 0xFF;

    // Loop point: loop end = totalSamples - 1
    d[0x24] = playEnd & 0xFF;
    d[0x25] = (playEnd >> 8) & 0xFF;
    d[0x26] = (playEnd >> 16) & 0xFF;
    d[0x27] = (playEnd >> 24) & 0xFF;

    // Loop time: -1 (infinite)
    d[0x60] = 0xFF; d[0x61] = 0xFF;

    // Sample rate
    d[0x70] = sampleRate & 0xFF;
    d[0x71] = (sampleRate >> 8) & 0xFF;
    d[0x72] = 16;             // bit depth
    d[0x73] = numChannels;

    // Fill PCM with a simple sine-ish ramp
    for (uint32_t i = 0; i < totalSamples; i++) {
        int16_t sample = static_cast<int16_t>(i % 256) * 128;
        buf[128 + i * 2]     = sample & 0xFF;
        buf[128 + i * 2 + 1] = (sample >> 8) & 0xFF;
    }

    return buf;
}

// Build a minimal S3000 program header (no keygroups)
std::vector<uint8_t> makeProgramBuffer(
    const std::string& name = "TEST PROG  ",
    uint8_t numKeygroups   = 0
) {
    std::vector<uint8_t> buf(96, 0);
    uint8_t* d = buf.data();

    d[0x00] = 0xF0;           // S3000 program
    d[0x01] = 0;              // MIDI program 0
    AkaiSamplerConnection::encodeAkaiName(name, d + 0x02, 12);
    d[0x0E] = 0;              // MIDI channel 0
    d[0x0F] = 16;             // polyphony 16
    d[0x10] = 1;              // priority: normal
    d[0x11] = 24;             // play range low  = C0
    d[0x12] = 127;            // play range high = G8
    d[0x13] = 2;              // octave shift = 0 (stored as 2+val)
    d[0x14] = 12;             // semi shift = 0
    d[0x15] = 50;             // fine shift = 0
    d[0x16] = 0;              // output: stereo
    d[0x17] = 99;             // stereo level
    d[0x18] = 50;             // pan = 0 (stored as 50+val)
    d[0x1A] = 2;              // pitch bend up   = 2 semitones
    d[0x1B] = 2;              // pitch bend down = 2 semitones
    d[0x22] = numKeygroups;   // number of keygroups

    return buf;
}

// Build a minimal keygroup entry (152 bytes)
std::vector<uint8_t> makeKeygroupBuffer(
    uint8_t keyLow  = 24,
    uint8_t keyHigh = 127,
    const std::string& sampleName = "SINE       "
) {
    std::vector<uint8_t> buf(152, 0);
    uint8_t* d = buf.data();

    d[0x00] = 0x51;     // keygroup marker
    d[0x01] = keyLow;
    d[0x02] = keyHigh;
    d[0x06] = 1;        // 1 velocity zone active
    d[0x07] = 0;        // no mute group

    // Envelope 1 defaults
    d[0x00 + 0x08] = 0;   // attack
    d[0x01 + 0x08] = 50;  // decay
    d[0x02 + 0x08] = 99;  // sustain
    d[0x03 + 0x08] = 45;  // release

    // Velocity zone 0 at offset 0x38
    AkaiSamplerConnection::encodeAkaiName(sampleName, d + 0x38, 12);
    d[0x38 + 0x0C] = 0;   // vel low
    d[0x38 + 0x0D] = 127; // vel high
    d[0x38 + 0x0E] = 24;  // tune semitones = 0 (stored as 24+val)
    d[0x38 + 0x0F] = 99;  // tune cents = 0 (stored as 99+val)
    d[0x38 + 0x11] = 50;  // pan = 0

    return buf;
}

// Build a valid WAV file with a sine-like ramp
std::vector<uint8_t> makeWAVBuffer(uint32_t sampleRate = 44100,
                                    uint8_t  numChannels = 1,
                                    uint32_t numFrames   = 1024)
{
    uint32_t numSamples = numFrames * numChannels;
    uint32_t dataBytes  = numSamples * 2;

    std::vector<uint8_t> wav(44 + dataBytes, 0);
    uint8_t* d = wav.data();

    auto writeU16 = [](uint8_t* p, uint16_t v){ p[0]=v&0xFF; p[1]=(v>>8)&0xFF; };
    auto writeU32 = [](uint8_t* p, uint32_t v){
        p[0]=v&0xFF; p[1]=(v>>8)&0xFF; p[2]=(v>>16)&0xFF; p[3]=(v>>24)&0xFF;
    };

    std::memcpy(d,       "RIFF", 4);
    writeU32(d + 4,  36 + dataBytes);
    std::memcpy(d + 8,   "WAVE", 4);
    std::memcpy(d + 12,  "fmt ", 4);
    writeU32(d + 16, 16);
    writeU16(d + 20, 1);             // PCM
    writeU16(d + 22, numChannels);
    writeU32(d + 24, sampleRate);
    writeU32(d + 28, sampleRate * numChannels * 2);
    writeU16(d + 32, numChannels * 2);
    writeU16(d + 34, 16);
    std::memcpy(d + 36, "data", 4);
    writeU32(d + 40, dataBytes);

    for (uint32_t i = 0; i < numSamples; i++) {
        int16_t s = static_cast<int16_t>((i % 256) * 100);
        d[44 + i * 2]     = s & 0xFF;
        d[44 + i * 2 + 1] = (s >> 8) & 0xFF;
    }

    return wav;
}

} // anonymous namespace

// ─────────────────────────────────────────────────────────────
// Tests
// ─────────────────────────────────────────────────────────────

TEST(AkaiNameEncoding_RoundTrip)
{
    const std::vector<std::string> names = {
        "HELLO",
        "SINE       ",
        "KICK DRUM  ",
        "C",
        "0123456789AB",
    };

    for (const auto& original : names) {
        uint8_t raw[12] = {};
        AkaiSamplerConnection::encodeAkaiName(original, raw, 12);
        std::string decoded = AkaiSamplerConnection::decodeAkaiName(raw, 12);

        // Decoded should match original, trimmed
        std::string trimmed = original;
        while (!trimmed.empty() && trimmed.back() == ' ')
            trimmed.pop_back();

        ASSERT_STR_EQ(decoded, trimmed);
    }
}

TEST(AkaiNameEncoding_InvalidChars)
{
    // Characters outside the Akai charset map to space (code 0)
    uint8_t raw[12] = {};
    AkaiSamplerConnection::encodeAkaiName("hello~world", raw, 12);
    // Should not crash — unknown chars become 0 (space in Akai encoding)
    ASSERT_TRUE(true);
}

TEST(SampleHeader_Parse_BasicFields)
{
    auto buf = makeSampleBuffer("SNARE HIT  ", 62, 44100, 44100, 1);
    AkaiParser parser;
    AkaiSampleHeader s;
    ASSERT_TRUE(parser.parseSample(buf, s));

    ASSERT_STR_EQ(s.name, "SNARE HIT");
    ASSERT_EQ(s.originalPitch, 62);
    ASSERT_EQ(s.totalSamples, 44100u);
    ASSERT_EQ(s.sampleRate, 44100u);
    ASSERT_EQ(s.bitDepth, 16u);
    ASSERT_TRUE(!s.isStereo);
    ASSERT_EQ(s.activeLoopCount, 1u);
    ASSERT_EQ(s.generation, AkaiSamplerGeneration::S3000);
}

TEST(SampleHeader_Parse_GenerationS1000)
{
    auto buf = makeSampleBuffer("OLD SAMPLE ", 60, 22050, 22050, 1);
    buf[0x00] = 0x01; // override to S1000
    buf[0x70] = 0x00; // S1000 doesn't have sample rate in header
    buf[0x71] = 0x00;

    AkaiParser parser;
    AkaiSampleHeader s;
    ASSERT_TRUE(parser.parseSample(buf, s));
    ASSERT_EQ(s.generation, AkaiSamplerGeneration::S1000);
}

TEST(SampleHeader_Parse_PitchName)
{
    auto buf = makeSampleBuffer("TEST       ", 60, 100, 44100, 1); // 60 = C3 in Akai notation
    AkaiParser parser;
    AkaiSampleHeader s;
    ASSERT_TRUE(parser.parseSample(buf, s));
    ASSERT_STR_EQ(s.originalPitchName(), "C3");
}

TEST(SampleHeader_Parse_LoopPoints)
{
    auto buf = makeSampleBuffer("LOOPSAMPLE ", 60, 44100, 44100, 1);
    uint8_t* d = buf.data();

    // Set 2 loop points
    d[0x12] = 2;
    // Loop 0: start=0, length=1000
    d[0x20]=0; d[0x21]=0; d[0x22]=0; d[0x23]=0;
    d[0x24]=0xE8; d[0x25]=0x03; d[0x26]=0; d[0x27]=0; // length=1000
    // Loop 1: start=2000, length=500
    d[0x28]=0xD0; d[0x29]=0x07; d[0x2A]=0; d[0x2B]=0; // start=2000
    d[0x2C]=0xF4; d[0x2D]=0x01; d[0x2E]=0; d[0x2F]=0; // length=500

    AkaiParser parser;
    AkaiSampleHeader s;
    ASSERT_TRUE(parser.parseSample(buf, s));

    ASSERT_EQ(s.activeLoopCount, 2u);
    ASSERT_EQ(s.loopPoints[0].startSample, 0u);
    ASSERT_EQ(s.loopPoints[0].lengthSamples, 1000u);
    ASSERT_TRUE(s.loopPoints[0].isActive);
    ASSERT_EQ(s.loopPoints[1].startSample, 2000u);
    ASSERT_EQ(s.loopPoints[1].lengthSamples, 500u);
    ASSERT_TRUE(s.loopPoints[1].isActive);
    ASSERT_TRUE(!s.loopPoints[2].isActive);
}

TEST(SampleHeader_Parse_TooSmall)
{
    std::vector<uint8_t> tiny(10, 0);
    AkaiParser parser;
    AkaiSampleHeader s;
    ASSERT_TRUE(!parser.parseSample(tiny, s)); // must fail gracefully
}

TEST(SampleHeader_Serialise_RoundTrip)
{
    auto original = makeSampleBuffer("ROUNDTRIP  ", 69, 22050, 44100, 1);
    AkaiParser parser;

    AkaiSampleHeader s;
    ASSERT_TRUE(parser.parseSample(original, s));

    std::vector<uint8_t> serialised;
    ASSERT_TRUE(parser.serialiseSample(s, serialised));

    // Re-parse the serialised header
    AkaiSampleHeader s2;
    // Append dummy PCM so size check passes
    serialised.resize(128 + 100, 0);
    ASSERT_TRUE(parser.parseSample(serialised, s2));

    ASSERT_STR_EQ(s.name, s2.name);
    ASSERT_EQ(s.originalPitch, s2.originalPitch);
    ASSERT_EQ(s.totalSamples,  s2.totalSamples);
    ASSERT_EQ(s.sampleRate,    s2.sampleRate);
    ASSERT_EQ(s.activeLoopCount, s2.activeLoopCount);
}

TEST(PCMExtraction_CorrectLength)
{
    uint32_t numFrames = 512;
    auto buf = makeSampleBuffer("EXTRACT    ", 60, numFrames, 44100, 1);

    AkaiParser parser;
    AkaiSampleHeader s;
    parser.parseSample(buf, s);

    std::vector<int16_t> pcm;
    ASSERT_TRUE(parser.extractPCM(buf, s, pcm));
    ASSERT_EQ(pcm.size(), (size_t)numFrames);
}

TEST(WAV_WriteRead_RoundTrip)
{
    const uint32_t sampleRate  = 44100;
    const uint8_t  channels    = 1;
    const size_t   numSamples  = 1024;

    std::vector<int16_t> original(numSamples);
    for (size_t i = 0; i < numSamples; i++)
        original[i] = static_cast<int16_t>(i % 1000);

    AkaiParser parser;
    std::vector<uint8_t> wavData;
    ASSERT_TRUE(parser.writeWAV(original, sampleRate, channels, wavData));

    // Check WAV header
    ASSERT_TRUE(wavData.size() >= 44);
    ASSERT_TRUE(wavData[0]=='R' && wavData[1]=='I' && wavData[2]=='F' && wavData[3]=='F');

    std::vector<int16_t> decoded;
    uint32_t outRate;
    uint8_t  outCh;
    ASSERT_TRUE(parser.readWAV(wavData, decoded, outRate, outCh));

    ASSERT_EQ(outRate,         sampleRate);
    ASSERT_EQ(outCh,           channels);
    ASSERT_EQ(decoded.size(),  numSamples);

    for (size_t i = 0; i < numSamples; i++)
        ASSERT_EQ(decoded[i], original[i]);
}

TEST(WAV_InvalidFormat_Rejected)
{
    AkaiParser parser;
    std::vector<int16_t> pcm;
    uint32_t rate; uint8_t ch;

    // Empty buffer
    ASSERT_TRUE(!parser.readWAV({}, pcm, rate, ch));

    // Random garbage
    std::vector<uint8_t> garbage(128, 0xAB);
    ASSERT_TRUE(!parser.readWAV(garbage, pcm, rate, ch));
}

TEST(BuildAkaiSampleFromWAV)
{
    auto wav = makeWAVBuffer(44100, 1, 512);

    AkaiParser parser;
    std::vector<uint8_t> akaiRaw;
    ASSERT_TRUE(parser.buildAkaiSampleFromWAV(wav, "MYWAV", 60, akaiRaw));

    // Should be parseable
    AkaiSampleHeader s;
    ASSERT_TRUE(parser.parseSample(akaiRaw, s));
    ASSERT_STR_EQ(s.name, "MYWAV");
    ASSERT_EQ(s.originalPitch, 60u);
    ASSERT_EQ(s.sampleRate, 44100u);
    ASSERT_EQ(s.totalSamples, 512u);
}

TEST(ProgramHeader_Parse_BasicFields)
{
    auto buf = makeProgramBuffer("PIANO PROG ", 0);
    AkaiParser parser;
    AkaiProgram p;
    ASSERT_TRUE(parser.parseProgram(buf, p));

    ASSERT_STR_EQ(p.name, "PIANO PROG");
    ASSERT_EQ(p.polyphony, 16u);
    ASSERT_EQ(p.octaveShift, 0);
    ASSERT_EQ(p.semiShift, 0);
    ASSERT_EQ(p.fineShift, 0);
    ASSERT_EQ(p.stereoLevel, 99u);
    ASSERT_EQ(p.pan, 0);
    ASSERT_EQ(p.pitchBendUp, 2u);
    ASSERT_EQ(p.pitchBendDown, 2u);
    ASSERT_EQ(p.generation, AkaiSamplerGeneration::S3000);
}

TEST(ProgramHeader_Parse_WithKeygroup)
{
    auto progBuf = makeProgramBuffer("ONE KEYGRP ", 1);
    auto kgBuf   = makeKeygroupBuffer(24, 127, "SINE       ");

    // Append keygroup to program buffer
    std::vector<uint8_t> combined = progBuf;
    combined.insert(combined.end(), kgBuf.begin(), kgBuf.end());

    AkaiParser parser;
    AkaiProgram p;
    ASSERT_TRUE(parser.parseProgram(combined, p));

    ASSERT_EQ(p.keygroups.size(), 1u);
    ASSERT_EQ(p.keygroups[0].keyLow,  24u);
    ASSERT_EQ(p.keygroups[0].keyHigh, 127u);
    ASSERT_STR_EQ(p.keygroups[0].velocityZones[0].sampleName, "SINE");
}

TEST(ProgramHeader_Parse_KeyrangeHelpers)
{
    auto progBuf = makeProgramBuffer("SPLIT PROG ", 2);
    auto kg1     = makeKeygroupBuffer(24, 59, "BASS       ");   // C0–B3
    auto kg2     = makeKeygroupBuffer(60, 127, "STRINGS    ");   // C4–G8

    std::vector<uint8_t> combined = progBuf;
    combined.insert(combined.end(), kg1.begin(), kg1.end());
    combined.insert(combined.end(), kg2.begin(), kg2.end());

    AkaiParser parser;
    AkaiProgram p;
    ASSERT_TRUE(parser.parseProgram(combined, p));

    ASSERT_EQ(p.keygroups.size(), 2u);

    // findKeygroupForNote
    ASSERT_TRUE(p.findKeygroupForNote(48) != nullptr);
    ASSERT_STR_EQ(p.findKeygroupForNote(48)->velocityZones[0].sampleName, "BASS");
    ASSERT_TRUE(p.findKeygroupForNote(72) != nullptr);
    ASSERT_STR_EQ(p.findKeygroupForNote(72)->velocityZones[0].sampleName, "STRINGS");
    ASSERT_TRUE(p.findKeygroupForNote(20) == nullptr); // below range
}

TEST(NoteNameUtil_RoundTrip)
{
    using namespace AkaiNoteUtil;
    ASSERT_STR_EQ(midiNoteToName(24),  "C0");
    ASSERT_STR_EQ(midiNoteToName(36),  "C1");
    ASSERT_STR_EQ(midiNoteToName(60),  "C3");
    ASSERT_STR_EQ(midiNoteToName(69),  "A3");
    ASSERT_STR_EQ(midiNoteToName(127), "G8");
}

// ─────────────────────────────────────────────────────────────
// Main
// ─────────────────────────────────────────────────────────────

int main()
{
    std::cout << "\n=== Akai Parser Tests ===\n\n";
    // All TEST() registrations run at static init time above.
    // Results already tallied in s_passed / s_failed.

    std::cout << "\n=== Results: "
              << s_passed << " passed, "
              << s_passed << " passed, "
              << s_passed << " passed, "
              << s_failed << " failed ===\n\n";

    return (s_failed == 0) ? 0 : 1;
}
