#pragma once

// TempeAudioProcessor.h
// JUCE AudioProcessor wrapper for the TEMPE sampler editor.
//
// TEMPE is a hardware editor, not an audio effect. This processor:
//   - Declares 0 audio inputs and 0 audio outputs
//   - Holds the AkaiSamplerConnection (SCSI device access)
//   - Holds the parsed sampler state (partitions, programs, samples)
//   - Exposes a simple API the TempeEditor calls on the message thread
//
// All SCSI I/O runs on a background thread managed by this class.
// Editor callbacks are dispatched back to the message thread via
// juce::MessageManager::callAsync.

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>

#include "AkaiSamplerConnection.h"
#include "AkaiParser.h"
#include "AkaiStructs.h"

#include <memory>
#include <functional>
#include <atomic>

// ── Connection state ──────────────────────────────────────────

enum class TempeConnectionState {
    Disconnected,
    Scanning,
    Connected,
    Error,
};

// ── Callbacks the Editor registers ───────────────────────────

struct TempeCallbacks {
    std::function<void(TempeConnectionState, const std::string& message)> onConnectionStateChanged;
    std::function<void(const std::vector<AkaiDeviceInfo>&)>              onDevicesFound;
    std::function<void(const std::vector<AkaiPartition>&)>               onPartitionsLoaded;
    std::function<void(const AkaiProgram&)>                              onProgramLoaded;
    std::function<void(const std::string& errorMessage)>                 onError;
};

// ── TempeAudioProcessor ────────────────────────────────────────

class TempeAudioProcessor  : public juce::AudioProcessor
{
public:
    TempeAudioProcessor();
    ~TempeAudioProcessor() override;

    // ── AudioProcessor interface ──────────────────────────────

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "TEMPE"; }

    bool   acceptsMidi()  const override { return false; }
    bool   producesMidi() const override { return false; }
    bool   isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int  getNumPrograms()                          override { return 1; }
    int  getCurrentProgram()                       override { return 0; }
    void setCurrentProgram(int)                    override {}
    const juce::String getProgramName(int)         override { return "Default"; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData)      override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // ── TEMPE API (called from editor on message thread) ───────

    // Scan all SCSI devices for Akai samplers.
    // Results delivered via TempeCallbacks::onDevicesFound.
    void scanForDevices();

    // Connect to a specific device (from the found list).
    void connectToDevice(const std::string& devicePath);

    // Disconnect from the current device.
    void disconnectDevice();

    // Load the full partition/volume/file tree from the connected device.
    // Results delivered via TempeCallbacks::onPartitionsLoaded.
    void loadPartitions();

    // Download and parse a program file.
    // Result delivered via TempeCallbacks::onProgramLoaded.
    void loadProgram(const AkaiFileEntry& file);

    // Download a sample file and export it as WAV to a local path.
    void exportSampleAsWAV(const AkaiFileEntry& file,
                           const juce::File& destPath);

    // ── State accessors ───────────────────────────────────────

    TempeConnectionState       getConnectionState() const { return m_state.load(); }
    const AkaiDeviceInfo&     getDeviceInfo()      const { return m_deviceInfo; }
    const std::vector<AkaiPartition>& getPartitions() const { return m_partitions; }

    // Register editor callbacks (replaces any previously registered set).
    void setCallbacks(TempeCallbacks cb) { m_callbacks = std::move(cb); }
    void clearCallbacks()               { m_callbacks = {}; }

private:

    // ── Background work ───────────────────────────────────────

    // All SCSI I/O runs here; never blocks the message thread.
    juce::ThreadPool m_threadPool { 1 };

    void runOnBackground(std::function<void()> task);

    // Safely dispatch a callback back to the JUCE message thread.
    template<typename Fn>
    void dispatchToEditor(Fn&& fn)
    {
        juce::MessageManager::callAsync(std::forward<Fn>(fn));
    }

    // ── SCSI / sampler state ──────────────────────────────────

    std::unique_ptr<AkaiSamplerConnection> m_connection;
    AkaiParser                             m_parser;
    AkaiDeviceInfo                         m_deviceInfo;
    std::vector<AkaiPartition>             m_partitions;

    std::atomic<TempeConnectionState> m_state { TempeConnectionState::Disconnected };

    // ── Editor callbacks ──────────────────────────────────────

    TempeCallbacks m_callbacks;

    // ── Saved state ───────────────────────────────────────────

    juce::String m_lastDevicePath;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TempeAudioProcessor)
};
