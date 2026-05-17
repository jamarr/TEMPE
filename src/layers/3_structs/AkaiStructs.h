#pragma once

// AkaiStructs.h
// Parsed representations of Akai S1000/S3000 binary data structures.
//
// These are the in-memory C++ forms — NOT raw packed structs.
// Parsing from raw bytes is handled by AkaiParser.
//
// Format references:
//   https://lsnl.jp/~ohsaki/software/akaitools/S3000-format.html
//   https://lakai.sourceforge.net/docs/s1000_sysex.html  (MIDI SysEx overlap)
//   akaiutil source (GNU GPL): https://sourceforge.net/projects/akaiutil/

#include <cstdint>
#include <string>
#include <vector>
#include <array>
#include <optional>

// ─────────────────────────────────────────────────────────────
// Enums
// ─────────────────────────────────────────────────────────────

enum class AkaiSamplerGeneration : uint8_t {
    S1000 = 1,
    S3000 = 3,
};

// Sample playback modes (byte 3 of sample header)
enum class AkaiPlaybackMode : uint8_t {
    LoopInRelease    = 0,   // Loop while note held, then play to end on release
    LoopUntilRelease = 1,   // Loop while note held, then stop on release
    NoLooping        = 2,   // Play once, ignore loop points
    PlayToEnd        = 3,   // Ignore note-off, play to end regardless
};

// Filter type (S3000 programs)
enum class AkaiFilterType : uint8_t {
    LowPass  = 0,
    BandPass = 1,
    HighPass = 2,
};

// Modulation source
enum class AkaiModSource : uint8_t {
    Off       = 0,
    Key       = 1,
    Velocity  = 2,
    Pressure  = 3,
    Modwheel  = 4,
    LFO1      = 5,
    LFO2      = 6,
    Envelope1 = 7,
    Envelope2 = 8,
    Envelope3 = 9,
};

// Pitch tracking
enum class AkaiPitchTrack : uint8_t {
    Track    = 0,
    Constant = 1,
};

// LFO waveform
enum class AkaiLFOWaveform : uint8_t {
    Triangle  = 0,
    Sine      = 1,
    Square    = 2,
    SawUp     = 3,
    SawDown   = 4,
    Random    = 5,
};

// Output assignment
enum class AkaiOutputBus : uint8_t {
    Stereo = 0,
    Out1   = 1,
    Out2   = 2,
    Out3   = 3,
    Out4   = 4,
    Out5   = 5,
    Out6   = 6,
    Out7   = 7,
    Out8   = 8,
};

// Note stealing priority
enum class AkaiPriority : uint8_t {
    Low    = 0,
    Normal = 1,
    High   = 2,
    Hold   = 3,
};

// Note-stealing mode
enum class AkaiNoteStealing : uint8_t {
    Oldest   = 0,
    Quietest = 1,
};

// ─────────────────────────────────────────────────────────────
// Sample
// ─────────────────────────────────────────────────────────────

struct AkaiLoopPoint {
    uint32_t startSample  = 0;     // Loop start, in sample frames
    uint32_t lengthSamples = 0;    // Loop length, in sample frames
    int16_t  loopTime     = -1;    // -1 = no loop time override (loop indefinitely)
                                   //  0+ = loop this many times then release
    bool     isActive     = false;
};

struct AkaiSampleHeader {
    AkaiSamplerGeneration generation = AkaiSamplerGeneration::S3000;

    std::string name;              // Up to 12 characters
    uint8_t     bandwidth         = 0;    // 0=20kHz, 1=10kHz (anti-aliasing)
    uint8_t     originalPitch     = 60;   // MIDI note: 24=C0, 60=C4, 127=G8
    int8_t      pitchSemitones    = 0;    // Coarse pitch offset (-24 to +24 semitones)
    int8_t      pitchCents        = 0;    // Fine pitch offset (-99 to +99 cents)

    AkaiPlaybackMode playbackMode  = AkaiPlaybackMode::LoopInRelease;

    uint32_t    totalSamples      = 0;    // Total length of audio data in samples
    uint32_t    playStartSample   = 0;    // Start point for playback
    uint32_t    playEndSample     = 0;    // End point for playback

    uint16_t    sampleRate        = 44100;
    uint8_t     bitDepth          = 16;
    bool        isStereo          = false;  // S3000 can have paired L/R samples
    std::string stereoPartnerName;           // Name of the other channel (if stereo)

    std::array<AkaiLoopPoint, 8> loopPoints; // Up to 8 loop points
    uint8_t     activeLoopCount   = 0;

    // Computed helpers
    double      durationSeconds() const {
        return (sampleRate > 0) ? static_cast<double>(totalSamples) / sampleRate : 0.0;
    }
    std::string originalPitchName() const;  // Returns e.g. "C4", "F#3"
};

// ─────────────────────────────────────────────────────────────
// Envelope
// ─────────────────────────────────────────────────────────────

// The S3000 uses 4-segment envelopes (ADSR) with velocity modulation.
// Values are 0–99 unless noted.
struct AkaiEnvelope {
    uint8_t  attack      = 0;     // Attack time (0=fastest)
    uint8_t  decay       = 50;    // Decay time
    uint8_t  sustain     = 99;    // Sustain level (0=silence, 99=full)
    uint8_t  release     = 45;    // Release time

    // Velocity modulation on A/D/R (each -50 to +50)
    int8_t   velocityAttack   = 0;
    int8_t   velocityRelease  = 0;
    int8_t   offVelocityRelease = 0;

    // Key tracking (0 = no tracking, 99 = full tracking)
    uint8_t  keyAttack    = 0;

    bool     attackHold   = false; // Hold at full attack level until note-off
};

// ─────────────────────────────────────────────────────────────
// LFO
// ─────────────────────────────────────────────────────────────

struct AkaiLFO {
    AkaiLFOWaveform waveform  = AkaiLFOWaveform::Triangle;
    uint8_t  speed            = 29;   // 0–99
    uint8_t  depth            = 2;    // 0–99 (depth of pitch modulation)
    uint8_t  delay            = 50;   // 0–99 (delay before LFO starts)
    bool     retrigger        = false; // Retrigger on each note-on
    bool     deSync           = false; // Desynchronise from other LFOs

    // Modulation depths from external sources (each 0–99)
    uint8_t  velToDepth       = 0;
    uint8_t  wheelToDepth     = 9;
    uint8_t  pressureToDepth  = 0;
    int8_t   pitchDepth       = 20;   // Amount of pitch modulation

    // Modulation of speed/depth/delay by key/velocity/pressure
    AkaiModSource speedMod    = AkaiModSource::Key;
    AkaiModSource depthMod    = AkaiModSource::Key;
    AkaiModSource delayMod    = AkaiModSource::Key;
};

// ─────────────────────────────────────────────────────────────
// Filter
// ─────────────────────────────────────────────────────────────

struct AkaiFilter {
    uint8_t       frequency   = 43;   // Cutoff, 0–99
    uint8_t       resonance   = 0;    // Q, 0–99
    AkaiFilterType type       = AkaiFilterType::LowPass;

    // Modulation amounts (-99 to +99)
    int8_t   velocityMod      = 20;
    int8_t   pressureMod      = 0;
    int8_t   envMod           = 50;   // Envelope 2 → filter
    int8_t   keyMod           = 0;    // Key tracking → filter
};

// ─────────────────────────────────────────────────────────────
// Velocity Zone (one keygroup contains up to 4)
// ─────────────────────────────────────────────────────────────

struct AkaiVelocityZone {
    std::string  sampleName;          // Name of the assigned sample (12 chars)
    uint8_t      velocityLow  = 0;    // 0–127
    uint8_t      velocityHigh = 127;  // 0–127
    int8_t       tuningSemitones = 0; // -24 to +24
    int8_t       tuningCents     = 0; // -99 to +99
    uint8_t      loudness        = 0; // 0–99 (extra volume scaling)
    int8_t       pan             = 0; // -50 (left) to +50 (right), 0=from program
    AkaiOutputBus outputOffset   = AkaiOutputBus::Stereo;
    AkaiPlaybackMode playback    = AkaiPlaybackMode::LoopInRelease;
    AkaiPitchTrack pitchTrack    = AkaiPitchTrack::Track;

    bool         isActive() const { return !sampleName.empty(); }
};

// ─────────────────────────────────────────────────────────────
// Keygroup
// ─────────────────────────────────────────────────────────────

struct AkaiKeygroup {
    // Key range for this keygroup
    uint8_t  keyLow           = 24;   // MIDI note 24 = C0 (Akai lowest)
    uint8_t  keyHigh          = 127;  // MIDI note 127 = G8

    // Per-keygroup filter and envelopes
    AkaiFilter   filter;
    AkaiEnvelope envelope1;   // Amplitude envelope
    AkaiEnvelope envelope2;   // Filter/modulation envelope

    // Mute group (0 = no group, 1–32 = mute group)
    uint8_t  muteGroup        = 0;

    // Up to 4 velocity zones (stacked by velocity)
    std::array<AkaiVelocityZone, 4> velocityZones;
    uint8_t  activeZoneCount  = 1;

    // Helpers
    bool     containsNote(uint8_t midiNote) const {
        return midiNote >= keyLow && midiNote <= keyHigh;
    }

    std::string keyLowName() const;   // Returns e.g. "C0"
    std::string keyHighName() const;
};

// ─────────────────────────────────────────────────────────────
// Program
// ─────────────────────────────────────────────────────────────

struct AkaiProgram {
    AkaiSamplerGeneration generation = AkaiSamplerGeneration::S3000;

    std::string  name;                // Up to 12 characters
    uint8_t      midiProgramNumber = 0;   // 0–127
    uint8_t      midiChannel       = 0;   // 0–15 (0xFF = OMNI)
    uint8_t      polyphony         = 16;  // 1–32
    AkaiPriority priority          = AkaiPriority::Normal;
    AkaiNoteStealing noteStealing  = AkaiNoteStealing::Oldest;
    bool         monoMode          = false;
    bool         keygroupXFade     = false;

    // Global key range (programs can restrict their zone)
    uint8_t      playRangeLow      = 24;
    uint8_t      playRangeHigh     = 127;

    // Pitch
    int8_t       octaveShift       = 0;   // -2 to +2 octaves
    int8_t       semiShift         = 0;   // -12 to +12 semitones
    int8_t       fineShift         = 0;   // -50 to +50 cents
    uint8_t      pitchBendUp       = 2;   // Semitones 0–12
    uint8_t      pitchBendDown     = 2;

    // Output
    uint8_t      stereoLevel       = 99;  // 0–99
    int8_t       pan               = 0;   // -50 to +50
    AkaiOutputBus outputBus        = AkaiOutputBus::Stereo;
    uint8_t      effectBusSend     = 0;   // 0–99 (level sent to EB16 effect)

    // Portamento
    bool         portamentoOn      = false;
    uint8_t      portamentoTime    = 0;   // 0–99
    bool         portamentoMode    = false; // false=rate, true=time

    // Modulation
    uint8_t      wheelToLFO1Pitch  = 0;   // Modwheel → LFO1 pitch depth
    uint8_t      wheelToLFO1Depth  = 0;
    uint8_t      pressureToLFO1    = 0;

    // LFOs (program-level; keygroups can override)
    AkaiLFO      lfo1;
    AkaiLFO      lfo2;

    // Program-level filter (applied before keygroup filter)
    AkaiFilter   filter;

    // Keygroups (the heart of the program)
    std::vector<AkaiKeygroup> keygroups;

    // Helpers
    const AkaiKeygroup* findKeygroupForNote(uint8_t midiNote) const {
        for (auto& kg : keygroups)
            if (kg.containsNote(midiNote))
                return &kg;
        return nullptr;
    }

    size_t keygroupCount() const { return keygroups.size(); }
};

// ─────────────────────────────────────────────────────────────
// Multi (Multi-timbral mode)
// ─────────────────────────────────────────────────────────────

struct AkaiMultiSlot {
    std::string  programName;        // Program assigned to this slot
    uint8_t      midiChannel  = 0;   // Override channel (0 = use program's)
    uint8_t      level        = 99;
    int8_t       pan          = 0;
    AkaiOutputBus output      = AkaiOutputBus::Stereo;
    int8_t       semiShift    = 0;
    int8_t       fineShift    = 0;
    uint8_t      keyLow       = 24;
    uint8_t      keyHigh      = 127;
    uint8_t      fxBus        = 0;
    uint8_t      fxSend       = 25;  // 0–99
    bool         isActive     = false;
};

struct AkaiMultiSetup {
    std::string                   name;
    std::array<AkaiMultiSlot, 16> slots;
};

// ─────────────────────────────────────────────────────────────
// Inline helpers — note name conversion
// ─────────────────────────────────────────────────────────────

namespace AkaiNoteUtil {

static const char* NOTE_NAMES[12] = {
    "C", "C#", "D", "D#", "E", "F",
    "F#", "G", "G#", "A", "A#", "B"
};

// Akai MIDI note range: 24 (C0) to 127 (G8)
inline std::string midiNoteToName(uint8_t note) {
    if (note < 24) return "??";
    int adjusted = note - 24;     // 0 = C0
    int octave   = adjusted / 12;
    int semitone = adjusted % 12;
    return std::string(NOTE_NAMES[semitone]) + std::to_string(octave);
}

inline uint8_t nameToMidiNote(const std::string& name) {
    // e.g. "C4" → 72, "F#2" → 54
    if (name.size() < 2) return 60;

    std::string notePart;
    std::string octavePart;
    size_t i = 0;

    notePart += name[i++];
    if (i < name.size() && name[i] == '#') {
        notePart += '#';
        i++;
    }

    octavePart = name.substr(i);
    int octave = std::stoi(octavePart);

    for (int s = 0; s < 12; s++) {
        if (NOTE_NAMES[s] == notePart)
            return static_cast<uint8_t>(24 + octave * 12 + s);
    }

    return 60; // default: C4
}

} // namespace AkaiNoteUtil

// Inline implementations of note name methods
inline std::string AkaiSampleHeader::originalPitchName() const {
    return AkaiNoteUtil::midiNoteToName(originalPitch);
}

inline std::string AkaiKeygroup::keyLowName() const {
    return AkaiNoteUtil::midiNoteToName(keyLow);
}

inline std::string AkaiKeygroup::keyHighName() const {
    return AkaiNoteUtil::midiNoteToName(keyHigh);
}
