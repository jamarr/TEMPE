// TempeAudioProcessor.cpp

#include "TempeAudioProcessor.h"
#include "TempeEditor.h"

// ── Constructor / Destructor ──────────────────────────────────

TempeAudioProcessor::TempeAudioProcessor()
    : AudioProcessor(BusesProperties())   // 0 in, 0 out
    , m_connection(std::make_unique<AkaiSamplerConnection>())
{
    m_connection->setLogCallback([this](const std::string& msg) {
        // DBG expands to nothing in Release; suppress the unused-param warning.
        juce::ignoreUnused(msg);
        DBG("[TEMPE SCSI] " << juce::String(msg));
    });
}

TempeAudioProcessor::~TempeAudioProcessor()
{
    m_threadPool.removeAllJobs(true, 2000);
    m_connection->disconnect();
}

// ── AudioProcessor interface ──────────────────────────────────

void TempeAudioProcessor::prepareToPlay(double /*sampleRate*/, int /*samplesPerBlock*/)
{
    // Nothing — TEMPE does no audio processing.
}

void TempeAudioProcessor::releaseResources()
{
    // Nothing.
}

void TempeAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                       juce::MidiBuffer& /*midiMessages*/)
{
    // Clear any audio that somehow ended up in the buffer.
    buffer.clear();
}

juce::AudioProcessorEditor* TempeAudioProcessor::createEditor()
{
    return new TempeEditor(*this);
}

void TempeAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    // Save the last-used device path so the editor can reconnect on reload.
    juce::XmlElement xml("TempeState");
    xml.setAttribute("devicePath", m_lastDevicePath);
    copyXmlToBinary(xml, destData);
}

void TempeAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        m_lastDevicePath = xml->getStringAttribute("devicePath");
}

// ── TEMPE API ──────────────────────────────────────────────────

void TempeAudioProcessor::runOnBackground(std::function<void()> task)
{
    m_threadPool.addJob([t = std::move(task)]{ t(); });
}

void TempeAudioProcessor::scanForDevices()
{
    m_state.store(TempeConnectionState::Scanning);

    if (m_callbacks.onConnectionStateChanged)
        m_callbacks.onConnectionStateChanged(TempeConnectionState::Scanning, "Scanning for devices…");

    runOnBackground([this]
    {
        auto devices = m_connection->findSamplers();

        dispatchToEditor([this, devices = std::move(devices)]() mutable
        {
            m_state.store(TempeConnectionState::Disconnected);

            if (m_callbacks.onDevicesFound)
                m_callbacks.onDevicesFound(devices);

            const std::string msg = devices.empty()
                ? "No Akai samplers found. Check SCSI connections and driver."
                : "Found " + std::to_string(devices.size()) + " device(s).";

            if (m_callbacks.onConnectionStateChanged)
                m_callbacks.onConnectionStateChanged(TempeConnectionState::Disconnected, msg);
        });
    });
}

void TempeAudioProcessor::connectToDevice(const std::string& devicePath)
{
    m_state.store(TempeConnectionState::Scanning);

    if (m_callbacks.onConnectionStateChanged)
        m_callbacks.onConnectionStateChanged(TempeConnectionState::Scanning,
                                             "Connecting to " + devicePath + "…");
    runOnBackground([this, devicePath]
    {
        const bool ok = m_connection->connect(devicePath);

        dispatchToEditor([this, ok, devicePath]
        {
            if (ok) {
                m_lastDevicePath = juce::String(devicePath);
                m_deviceInfo     = m_connection->getDeviceInfo();
                m_state.store(TempeConnectionState::Connected);

                const std::string msg = "Connected: "
                    + m_deviceInfo.vendorId + " " + m_deviceInfo.productId;

                if (m_callbacks.onConnectionStateChanged)
                    m_callbacks.onConnectionStateChanged(TempeConnectionState::Connected, msg);
            } else {
                m_state.store(TempeConnectionState::Error);

                if (m_callbacks.onConnectionStateChanged)
                    m_callbacks.onConnectionStateChanged(TempeConnectionState::Error,
                        "Failed to connect to " + devicePath +
                        ". Check that you are running as Administrator.");
            }
        });
    });
}

void TempeAudioProcessor::disconnectDevice()
{
    runOnBackground([this]
    {
        m_connection->disconnect();
        m_partitions.clear();

        dispatchToEditor([this]
        {
            m_state.store(TempeConnectionState::Disconnected);
            m_deviceInfo = {};

            if (m_callbacks.onConnectionStateChanged)
                m_callbacks.onConnectionStateChanged(TempeConnectionState::Disconnected,
                                                     "Disconnected.");
        });
    });
}

void TempeAudioProcessor::loadPartitions()
{
    if (m_state.load() != TempeConnectionState::Connected) return;

    runOnBackground([this]
    {
        std::vector<AkaiPartition> partitions;

        const bool ok = m_connection->readPartitions(partitions,
            [this](float progress, const std::string& status)
            {
                // DBG expands to nothing in Release; suppress unused-param warnings.
                juce::ignoreUnused(progress, status);
                DBG("[TEMPE] " << progress * 100.0f << "% — " << juce::String(status));
            });

        dispatchToEditor([this, ok, partitions = std::move(partitions)]() mutable
        {
            if (ok) {
                m_partitions = std::move(partitions);

                if (m_callbacks.onPartitionsLoaded)
                    m_callbacks.onPartitionsLoaded(m_partitions);
            } else {
                if (m_callbacks.onError)
                    m_callbacks.onError("Failed to read partition table from device.");
            }
        });
    });
}

void TempeAudioProcessor::loadProgram(const AkaiFileEntry& file)
{
    if (m_state.load() != TempeConnectionState::Connected) return;

    runOnBackground([this, file]
    {
        std::vector<uint8_t> raw;
        const bool ok = m_connection->downloadFile(file, raw);

        if (!ok) {
            dispatchToEditor([this, file]{
                if (m_callbacks.onError)
                    m_callbacks.onError("Failed to download '" + file.name + "'.");
            });
            return;
        }

        AkaiProgram program;
        const bool parsed = m_parser.parseProgram(raw, program);

        dispatchToEditor([this, parsed, program = std::move(program), file]() mutable
        {
            if (parsed) {
                if (m_callbacks.onProgramLoaded)
                    m_callbacks.onProgramLoaded(program);
            } else {
                if (m_callbacks.onError)
                    m_callbacks.onError("Failed to parse program '" + file.name + "'.");
            }
        });
    });
}

void TempeAudioProcessor::exportSampleAsWAV(const AkaiFileEntry& file,
                                            const juce::File& destPath)
{
    if (m_state.load() != TempeConnectionState::Connected) return;

    runOnBackground([this, file, destPath]
    {
        std::vector<uint8_t> raw;
        if (!m_connection->downloadFile(file, raw)) {
            dispatchToEditor([this, file]{
                if (m_callbacks.onError)
                    m_callbacks.onError("Download failed: " + file.name);
            });
            return;
        }

        AkaiSampleHeader header;
        if (!m_parser.parseSample(raw, header)) {
            dispatchToEditor([this, file]{
                if (m_callbacks.onError)
                    m_callbacks.onError("Parse failed: " + file.name);
            });
            return;
        }

        std::vector<int16_t> pcm;
        if (!m_parser.extractPCM(raw, header, pcm)) {
            dispatchToEditor([this, file]{
                if (m_callbacks.onError)
                    m_callbacks.onError("PCM extraction failed: " + file.name);
            });
            return;
        }

        std::vector<uint8_t> wavData;
        const uint8_t channels = header.isStereo ? 2 : 1;
        if (!m_parser.writeWAV(pcm, header.sampleRate, channels, wavData)) {
            dispatchToEditor([this, file]{
                if (m_callbacks.onError)
                    m_callbacks.onError("WAV write failed: " + file.name);
            });
            return;
        }

        destPath.replaceWithData(wavData.data(), wavData.size());

        dispatchToEditor([this, destPath, file]{
            if (m_callbacks.onConnectionStateChanged)
                m_callbacks.onConnectionStateChanged(
                    m_state.load(),
                    "Exported " + file.name + " → " + destPath.getFileName().toStdString());
        });
    });
}

// ── Plugin factory ────────────────────────────────────────────

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TempeAudioProcessor();
}
