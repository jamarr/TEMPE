#pragma once

// AkaiParser.h
// Parses raw Akai S1000/S3000 binary file data into AkaiStructs.
//
// Usage:
//   std::vector<uint8_t> rawBytes = ...; // downloaded via AkaiSamplerConnection
//
//   AkaiParser parser;
//   parser.setLogCallback([](const std::string& s){ std::cout << s << "\n"; });
//
//   // Parse a sample
//   AkaiSampleHeader sample;
//   if (parser.parseSample(rawBytes, sample))
//       std::cout << sample.name << " @ " << sample.originalPitchName() << "\n";
//
//   // Parse a program
//   AkaiProgram program;
//   if (parser.parseProgram(rawBytes, program))
//       std::cout << program.name << " — " << program.keygroupCount() << " keygroups\n";
//
//   // Roundtrip: re-serialise back to Akai binary
//   std::vector<uint8_t> serialised;
//   if (parser.serialiseSample(sample, serialised)) { /* upload */ }

#include "AkaiStructs.h"
#include "AkaiSamplerConnection.h"  // for decodeAkaiName / encodeAkaiName

#include <functional>
#include <string>
#include <vector>
#include <cstdint>

class AkaiParser {
public:
    using LogCallback = std::function<void(const std::string&)>;

    AkaiParser() = default;

    void setLogCallback(LogCallback cb) { m_log = cb; }

    // ── Parse raw bytes → structs ─────────────────────────────

    bool parseSample (const std::vector<uint8_t>& raw, AkaiSampleHeader& out);
    bool parseProgram(const std::vector<uint8_t>& raw, AkaiProgram&       out);

    // Detect type from the header byte without full parse
    AkaiSamplerGeneration detectGeneration(const std::vector<uint8_t>& raw);

    // ── Serialise structs → raw bytes ─────────────────────────

    bool serialiseSample (const AkaiSampleHeader& in, std::vector<uint8_t>& out);
    bool serialiseProgram(const AkaiProgram&       in, std::vector<uint8_t>& out);

    // ── WAV I/O ───────────────────────────────────────────────

    // Extract raw 16-bit PCM audio from after the sample header
    bool extractPCM(const std::vector<uint8_t>& raw,
                    const AkaiSampleHeader&       header,
                    std::vector<int16_t>&         outPCM);

    // Wrap PCM + header into a standard WAV file
    bool writeWAV(const std::vector<int16_t>& pcm,
                  uint32_t                     sampleRate,
                  uint8_t                      numChannels,
                  std::vector<uint8_t>&         outWAV);

    // Parse a WAV file into PCM + metadata
    bool readWAV(const std::vector<uint8_t>& wavData,
                 std::vector<int16_t>&        outPCM,
                 uint32_t&                    outSampleRate,
                 uint8_t&                     outNumChannels);

    // Build a complete Akai sample file (header + PCM) from WAV
    bool buildAkaiSampleFromWAV(const std::vector<uint8_t>& wavData,
                                 const std::string&           name,
                                 uint8_t                      originalPitch,
                                 std::vector<uint8_t>&         outRaw);

private:
    // ── Internal parse helpers ────────────────────────────────

    bool parseSampleHeaderS1000(const uint8_t* data, size_t len, AkaiSampleHeader& out);
    bool parseSampleHeaderS3000(const uint8_t* data, size_t len, AkaiSampleHeader& out);

    bool parseProgramHeaderS1000(const uint8_t* data, size_t len, AkaiProgram& out);
    bool parseProgramHeaderS3000(const uint8_t* data, size_t len, AkaiProgram& out);

    bool parseKeygroup(const uint8_t* data, size_t len, AkaiKeygroup& out);
    bool parseVelocityZone(const uint8_t* data, AkaiVelocityZone& out);
    bool parseEnvelope(const uint8_t* data, AkaiEnvelope& out);
    bool parseLFO(const uint8_t* data, AkaiLFO& out);
    bool parseFilter(const uint8_t* data, AkaiFilter& out);

    // ── Internal serialise helpers ────────────────────────────

    void serialiseSampleHeaderS3000(const AkaiSampleHeader& h, uint8_t* out);
    void serialiseProgramHeaderS3000(const AkaiProgram& p, uint8_t* out);
    void serialiseKeygroup(const AkaiKeygroup& kg, uint8_t* out);
    void serialiseVelocityZone(const AkaiVelocityZone& vz, uint8_t* out);
    void serialiseEnvelope(const AkaiEnvelope& env, uint8_t* out);

    // ── Byte helpers ──────────────────────────────────────────

    static uint16_t readU16LE(const uint8_t* p) {
        return static_cast<uint16_t>(p[0] | (p[1] << 8));
    }
    static uint32_t readU32LE(const uint8_t* p) {
        return static_cast<uint32_t>(p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24));
    }
    static int16_t  readS16LE(const uint8_t* p) {
        return static_cast<int16_t>(readU16LE(p));
    }
    static void     writeU16LE(uint8_t* p, uint16_t v) {
        p[0] = v & 0xFF; p[1] = (v >> 8) & 0xFF;
    }
    static void     writeU32LE(uint8_t* p, uint32_t v) {
        p[0] = v & 0xFF; p[1] = (v >> 8) & 0xFF;
        p[2] = (v >> 16) & 0xFF; p[3] = (v >> 24) & 0xFF;
    }
    static void     writeS16LE(uint8_t* p, int16_t v) {
        writeU16LE(p, static_cast<uint16_t>(v));
    }

    void log(const std::string& msg) { if (m_log) m_log(msg); }

    LogCallback m_log;
};
