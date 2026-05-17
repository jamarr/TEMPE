// TempeEditor.cpp

#include "TempeEditor.h"

// ── Colours ───────────────────────────────────────────────────

namespace TempeColours {
    const juce::Colour background    { 0xFF1A1A2E };
    const juce::Colour panelBg       { 0xFF16213E };
    const juce::Colour accent        { 0xFF0F3460 };
    const juce::Colour highlight     { 0xFFE94560 };
    const juce::Colour text          { 0xFFEEEEEE };
    const juce::Colour textDim       { 0xFF888888 };
    const juce::Colour sliderTrack   { 0xFF0F3460 };
    const juce::Colour statusBar     { 0xFF0D0D1A };
    const juce::Colour statusError   { 0xFF8B0000 };
    const juce::Colour waveform      { 0xFF00C896 };
    const juce::Colour loopPoint     { 0xFFFFAA00 };
}

static constexpr int STATUS_BAR_H = 24;
static constexpr int EDITOR_W     = 900;
static constexpr int EDITOR_H     = 600;

// ═════════════════════════════════════════════════════════════
// TempeEditor
// ═════════════════════════════════════════════════════════════

TempeEditor::TempeEditor(TempeAudioProcessor& processor)
    : AudioProcessorEditor(processor)
    , m_processor(processor)
{
    setSize(EDITOR_W, EDITOR_H);
    setResizable(true, true);
    setResizeLimits(720, 480, 1920, 1200);

    m_connectionPanel  = std::make_unique<ConnectionPanel>(processor);
    m_explorerPanel    = std::make_unique<ExplorerPanel>(processor);
    m_programPanel     = std::make_unique<ProgramEditorPanel>(processor);
    m_wavePanel        = std::make_unique<WaveEditorPanel>(processor);
    m_statusBar        = std::make_unique<TempeStatusBar>();

    m_tabs.addTab("Connection",     TempeColours::panelBg, m_connectionPanel.get(), false);
    m_tabs.addTab("Explorer",       TempeColours::panelBg, m_explorerPanel.get(),   false);
    m_tabs.addTab("Program Editor", TempeColours::panelBg, m_programPanel.get(),    false);
    m_tabs.addTab("Wave Editor",    TempeColours::panelBg, m_wavePanel.get(),       false);

    m_tabs.setColour(juce::TabbedComponent::backgroundColourId, TempeColours::background);
    m_tabs.setColour(juce::TabbedButtonBar::tabTextColourId,    TempeColours::text);

    addAndMakeVisible(m_tabs);
    addAndMakeVisible(*m_statusBar);

    setupCallbacks();
}

TempeEditor::~TempeEditor()
{
    m_processor.clearCallbacks();
}

void TempeEditor::paint(juce::Graphics& g)
{
    g.fillAll(TempeColours::background);
}

void TempeEditor::resized()
{
    auto bounds = getLocalBounds();
    m_statusBar->setBounds(bounds.removeFromBottom(STATUS_BAR_H));
    m_tabs.setBounds(bounds);
}

void TempeEditor::setupCallbacks()
{
    TempeCallbacks cb;

    cb.onConnectionStateChanged = [this](TempeConnectionState state,
                                          const std::string& msg)
    {
        m_statusBar->setStatus(juce::String(msg));
        m_connectionPanel->onConnectionStateChanged(state, msg);
    };

    cb.onDevicesFound = [this](const std::vector<AkaiDeviceInfo>& devices)
    {
        m_connectionPanel->onDevicesFound(devices);
    };

    cb.onPartitionsLoaded = [this](const std::vector<AkaiPartition>& partitions)
    {
        m_explorerPanel->onPartitionsLoaded(partitions);
        m_tabs.setCurrentTabIndex(1);  // Switch to Explorer
        m_statusBar->setStatus("Disk loaded — " +
            juce::String((int)partitions.size()) + " partition(s).");
    };

    cb.onProgramLoaded = [this](const AkaiProgram& program)
    {
        m_programPanel->onProgramLoaded(program);
        m_tabs.setCurrentTabIndex(2);  // Switch to Program Editor
        m_statusBar->setStatus("Loaded program: " + juce::String(program.name));
    };

    cb.onError = [this](const std::string& error)
    {
        m_statusBar->setError(juce::String(error));
    };

    m_processor.setCallbacks(std::move(cb));
}

// ═════════════════════════════════════════════════════════════
// ConnectionPanel
// ═════════════════════════════════════════════════════════════

ConnectionPanel::ConnectionPanel(TempeAudioProcessor& p)
    : m_processor(p)
{
    m_listModel.owner = this;

    m_deviceListLabel.setText("SCSI Devices", juce::dontSendNotification);
    m_deviceListLabel.setColour(juce::Label::textColourId, TempeColours::text);
    addAndMakeVisible(m_deviceListLabel);

    m_deviceList.setModel(&m_listModel);
    m_deviceList.setColour(juce::ListBox::backgroundColourId, TempeColours::accent);
    m_deviceList.setColour(juce::ListBox::textColourId,       TempeColours::text);
    addAndMakeVisible(m_deviceList);

    m_scanButton.onClick = [this]{ m_processor.scanForDevices(); };
    m_scanButton.setColour(juce::TextButton::buttonColourId,    TempeColours::accent);
    m_scanButton.setColour(juce::TextButton::textColourOffId,   TempeColours::text);
    addAndMakeVisible(m_scanButton);

    m_connectButton.onClick = [this]
    {
        const int row = m_deviceList.getSelectedRow();
        if (row >= 0 && row < (int)m_devices.size())
            m_processor.connectToDevice(m_devices[row].devicePath);
    };
    m_connectButton.setColour(juce::TextButton::buttonColourId,  TempeColours::highlight);
    m_connectButton.setColour(juce::TextButton::textColourOffId, TempeColours::text);
    addAndMakeVisible(m_connectButton);

    m_disconnectButton.onClick = [this]{ m_processor.disconnectDevice(); };
    m_disconnectButton.setColour(juce::TextButton::buttonColourId,  TempeColours::accent);
    m_disconnectButton.setColour(juce::TextButton::textColourOffId, TempeColours::text);
    addAndMakeVisible(m_disconnectButton);

    m_statusLabel.setColour(juce::Label::textColourId, TempeColours::textDim);
    m_statusLabel.setText("Click 'Scan for Samplers' to detect your Akai.",
                           juce::dontSendNotification);
    addAndMakeVisible(m_statusLabel);

    m_deviceInfoLabel.setColour(juce::Label::textColourId, TempeColours::text);
    m_deviceInfoLabel.setJustificationType(juce::Justification::topLeft);
    addAndMakeVisible(m_deviceInfoLabel);

    updateButtonState();
}

void ConnectionPanel::paint(juce::Graphics& g)
{
    g.fillAll(TempeColours::panelBg);

    // Section header
    g.setColour(TempeColours::highlight);
    g.drawLine(20.0f, 48.0f, (float)getWidth() - 20.0f, 48.0f, 1.0f);
}

void ConnectionPanel::resized()
{
    auto area = getLocalBounds().reduced(20);

    m_deviceListLabel.setBounds(area.removeFromTop(24));
    area.removeFromTop(4);
    m_deviceList.setBounds(area.removeFromTop(160));
    area.removeFromTop(10);

    auto buttonRow = area.removeFromTop(32);
    m_scanButton.setBounds(buttonRow.removeFromLeft(160));
    buttonRow.removeFromLeft(8);
    m_connectButton.setBounds(buttonRow.removeFromLeft(120));
    buttonRow.removeFromLeft(8);
    m_disconnectButton.setBounds(buttonRow.removeFromLeft(120));

    area.removeFromTop(10);
    m_statusLabel.setBounds(area.removeFromTop(22));
    area.removeFromTop(10);
    m_deviceInfoLabel.setBounds(area);
}

void ConnectionPanel::onDevicesFound(const std::vector<AkaiDeviceInfo>& devices)
{
    m_devices = devices;
    m_deviceList.updateContent();
    m_deviceList.repaint();

    if (devices.empty()) {
        m_statusLabel.setText("No Akai samplers found on SCSI bus.",
                               juce::dontSendNotification);
    } else {
        m_statusLabel.setText(juce::String((int)devices.size()) +
                              " device(s) found. Select one and click Connect.",
                              juce::dontSendNotification);
    }
    updateButtonState();
}

void ConnectionPanel::onConnectionStateChanged(TempeConnectionState state,
                                                const std::string& message)
{
    m_statusLabel.setText(juce::String(message), juce::dontSendNotification);

    if (state == TempeConnectionState::Connected) {
        const auto& info = m_processor.getDeviceInfo();
        const juce::String details =
            "Vendor:    " + juce::String(info.vendorId) + "\n" +
            "Product:   " + juce::String(info.productId) + "\n" +
            "Revision:  " + juce::String(info.productRevision) + "\n" +
            "Path:      " + juce::String(info.devicePath);
        m_deviceInfoLabel.setText(details, juce::dontSendNotification);
    } else {
        m_deviceInfoLabel.setText("", juce::dontSendNotification);
    }

    updateButtonState();
}

void ConnectionPanel::updateButtonState()
{
    const bool connected = (m_processor.getConnectionState() ==
                             TempeConnectionState::Connected);
    const bool scanning  = (m_processor.getConnectionState() ==
                             TempeConnectionState::Scanning);

    m_scanButton.setEnabled(!scanning && !connected);
    m_connectButton.setEnabled(!scanning && !connected &&
                                m_deviceList.getSelectedRow() >= 0);
    m_disconnectButton.setEnabled(connected);
}

int ConnectionPanel::DeviceListModel::getNumRows()
{
    return owner ? (int)owner->m_devices.size() : 0;
}

void ConnectionPanel::DeviceListModel::paintListBoxItem(int row, juce::Graphics& g,
                                                         int w, int h, bool selected)
{
    if (!owner || row >= (int)owner->m_devices.size()) return;

    if (selected)
        g.fillAll(TempeColours::highlight.withAlpha(0.4f));

    const auto& dev = owner->m_devices[row];

    g.setColour(TempeColours::text);
    g.setFont(juce::Font(juce::FontOptions{}.withHeight(14.0f)));

    const juce::String label = juce::String(dev.vendorId) + " " +
                                juce::String(dev.productId) + "  [" +
                                juce::String(dev.devicePath) + "]" +
                                (dev.isReady ? "" : "  (not ready)");
    g.drawText(label, 8, 0, w - 8, h, juce::Justification::centredLeft);
}

// ═════════════════════════════════════════════════════════════
// ExplorerPanel
// ═════════════════════════════════════════════════════════════

// ── Tree item types ───────────────────────────────────────────

class PartitionItem;
class VolumeItem;
class FileItem;

class FileItem : public juce::TreeViewItem
{
public:
    FileItem(TempeAudioProcessor& p, const AkaiFileEntry& f)
        : m_processor(p), m_file(f) {}

    bool mightContainSubItems() override { return false; }

    juce::String getUniqueName() const override
    {
        return juce::String(m_file.name) + "_" + juce::String(m_file.startBlock);
    }

    void paintItem(juce::Graphics& g, int width, int height) override
    {
        const bool isProgram =
            (m_file.type == AkaiFileType::S3000Program ||
             m_file.type == AkaiFileType::S1000Program);

        g.setColour(isProgram ? TempeColours::highlight : TempeColours::text);
        g.setFont(juce::Font(juce::FontOptions{}.withHeight(13.0f)));

        const juce::String label =
            juce::String(m_file.name) + "  [" +
            juce::String(akaiFileTypeName(m_file.type)) + "  " +
            juce::String((int)(m_file.sizeBytes / 1024)) + " KB]";

        g.drawText(label, 4, 0, width - 4, height, juce::Justification::centredLeft);
    }

    void itemDoubleClicked(const juce::MouseEvent&) override
    {
        if (m_file.type == AkaiFileType::S3000Program ||
            m_file.type == AkaiFileType::S1000Program)
        {
            m_processor.loadProgram(m_file);
        }
        else if (m_file.type == AkaiFileType::S3000Sample ||
                 m_file.type == AkaiFileType::S1000Sample)
        {
            // JUCE 8: FileChooser must be heap-allocated and kept alive via shared_ptr
            // until the async callback fires.
            auto chooser = std::make_shared<juce::FileChooser>(
                "Export sample as WAV",
                juce::File::getSpecialLocation(juce::File::userDesktopDirectory),
                "*.wav");

            auto  fileEntry = m_file;
            auto* procPtr   = &m_processor;

            chooser->launchAsync(
                juce::FileBrowserComponent::saveMode |
                juce::FileBrowserComponent::canSelectFiles,
                [chooser, fileEntry, procPtr](const juce::FileChooser& fc)
                {
                    const juce::File dest = fc.getResult();
                    if (dest != juce::File{})
                        procPtr->exportSampleAsWAV(fileEntry, dest);
                });
        }
    }

private:
    TempeAudioProcessor& m_processor;
    AkaiFileEntry       m_file;
};

class VolumeItem : public juce::TreeViewItem
{
public:
    VolumeItem(TempeAudioProcessor& p, const AkaiVolume& v)
        : m_processor(p), m_volume(v)
    {
        for (const auto& f : v.files)
            addSubItem(new FileItem(p, f));
    }

    bool mightContainSubItems() override { return !m_volume.files.empty(); }

    juce::String getUniqueName() const override
    {
        return juce::String(m_volume.name) + "_" + juce::String(m_volume.startBlock);
    }

    void paintItem(juce::Graphics& g, int width, int height) override
    {
        g.setColour(TempeColours::waveform);
        g.setFont(juce::Font(juce::FontOptions{}.withHeight(14.0f)).boldened());

        const juce::String label =
            juce::String("[V]  ") +                // volume prefix
            juce::String(m_volume.name) + "  (" +
            juce::String((int)m_volume.files.size()) + " files)";

        g.drawText(label, 4, 0, width - 4, height, juce::Justification::centredLeft);
    }

private:
    TempeAudioProcessor& m_processor;
    AkaiVolume          m_volume;
};

class PartitionItem : public juce::TreeViewItem
{
public:
    PartitionItem(TempeAudioProcessor& p, const AkaiPartition& part, int index)
        : m_processor(p), m_partition(part), m_index(index)
    {
        for (const auto& v : part.volumes)
            if (v.type != AkaiVolumeType::Inactive)
                addSubItem(new VolumeItem(p, v));
    }

    bool mightContainSubItems() override { return !m_partition.volumes.empty(); }

    juce::String getUniqueName() const override
    {
        return "Partition_" + juce::String(m_index);
    }

    void paintItem(juce::Graphics& g, int width, int height) override
    {
        g.setColour(TempeColours::highlight);
        g.setFont(juce::Font(juce::FontOptions{}.withHeight(14.0f)).boldened());

        const juce::String label =
            "Partition " + juce::String(m_index + 1) + "  (" +
            juce::String((int)m_partition.volumes.size()) + " volumes)";

        g.drawText(label, 4, 0, width - 4, height, juce::Justification::centredLeft);
    }

private:
    TempeAudioProcessor& m_processor;
    AkaiPartition       m_partition;
    int                 m_index;
};

// Root wrapper that holds all partitions as children
class RootItem : public juce::TreeViewItem
{
public:
    RootItem(TempeAudioProcessor& p, const std::vector<AkaiPartition>& partitions)
    {
        int i = 0;
        for (const auto& part : partitions)
            addSubItem(new PartitionItem(p, part, i++));
    }
    bool mightContainSubItems() override { return true; }
    juce::String getUniqueName() const override { return "root"; }
    void paintItem(juce::Graphics&, int, int) override {}
};

// ── ExplorerPanel ─────────────────────────────────────────────

ExplorerPanel::ExplorerPanel(TempeAudioProcessor& p)
    : m_processor(p)
{
    m_loadButton.onClick = [this]{ m_processor.loadPartitions(); };
    m_loadButton.setColour(juce::TextButton::buttonColourId,  TempeColours::accent);
    m_loadButton.setColour(juce::TextButton::textColourOffId, TempeColours::text);
    addAndMakeVisible(m_loadButton);

    m_tree.setColour(juce::TreeView::backgroundColourId, TempeColours::panelBg);
    m_tree.setDefaultOpenness(true);
    addAndMakeVisible(m_tree);
}

ExplorerPanel::~ExplorerPanel()
{
    m_tree.setRootItem(nullptr);
}

void ExplorerPanel::paint(juce::Graphics& g)
{
    g.fillAll(TempeColours::panelBg);

    if (m_rootItem == nullptr) {
        g.setColour(TempeColours::textDim);
        g.setFont(14.0f);
        g.drawText("Connect to a sampler, then click 'Load Disk'.",
                   getLocalBounds().reduced(20).withTrimmedTop(60),
                   juce::Justification::centredTop);
    }
}

void ExplorerPanel::resized()
{
    auto area = getLocalBounds().reduced(8);
    m_loadButton.setBounds(area.removeFromTop(32).removeFromLeft(140));
    area.removeFromTop(6);
    m_tree.setBounds(area);
}

void ExplorerPanel::onPartitionsLoaded(const std::vector<AkaiPartition>& partitions)
{
    m_tree.setRootItem(nullptr);
    m_rootItem = std::make_unique<RootItem>(m_processor, partitions);
    m_tree.setRootItem(m_rootItem.get());
    m_tree.setRootItemVisible(false);
    repaint();
}

// ═════════════════════════════════════════════════════════════
// ProgramEditorPanel
// ═════════════════════════════════════════════════════════════

ProgramEditorPanel::ProgramEditorPanel(TempeAudioProcessor& p)
    : m_processor(p)
{
    auto addLabel = [this](juce::Label& l, const juce::String& text, bool bold = false)
    {
        l.setText(text, juce::dontSendNotification);
        l.setColour(juce::Label::textColourId, bold ? TempeColours::text : TempeColours::textDim);
        if (bold) l.setFont(juce::Font(juce::FontOptions{}.withHeight(14.0f)).boldened());
        addAndMakeVisible(l);
    };

    addLabel(m_programNameLabel, "Program:");
    addAndMakeVisible(m_programName);
    m_programName.setColour(juce::Label::textColourId, TempeColours::text);
    m_programName.setText("(no program loaded)", juce::dontSendNotification);

    addLabel(m_keygroupCountLabel, "Keygroups:");
    addAndMakeVisible(m_keygroupCount);
    m_keygroupCount.setColour(juce::Label::textColourId, TempeColours::text);

    addLabel(m_kgLabel, "Editing keygroup:");
    addAndMakeVisible(m_kgSelector);
    m_kgSelector.setColour(juce::ComboBox::backgroundColourId, TempeColours::accent);
    m_kgSelector.setColour(juce::ComboBox::textColourId,       TempeColours::text);
    m_kgSelector.onChange = [this]{ loadKeygroup(m_kgSelector.getSelectedItemIndex()); };

    addLabel(m_filterLabel, "FILTER", true);
    configureSlider(m_cutoffSlider,    m_cutoffLabel,    "Cutoff",    0, 99);
    configureSlider(m_resonanceSlider, m_resonanceLabel, "Resonance", 0, 15);

    addLabel(m_ampEnvLabel, "AMP ENV", true);
    configureSlider(m_ampAttack,  m_cutoffLabel,    "A", 0, 99);
    configureSlider(m_ampDecay,   m_resonanceLabel, "D", 0, 99);
    configureSlider(m_ampSustain, m_cutoffLabel,    "S", 0, 99);
    configureSlider(m_ampRelease, m_resonanceLabel, "R", 0, 99);

    addLabel(m_fltEnvLabel, "FILTER ENV", true);
    configureSlider(m_fltAttack,  m_cutoffLabel,    "A", 0, 99);
    configureSlider(m_fltDecay,   m_resonanceLabel, "D", 0, 99);
    configureSlider(m_fltSustain, m_cutoffLabel,    "S", 0, 99);
    configureSlider(m_fltRelease, m_resonanceLabel, "R", 0, 99);
}

void ProgramEditorPanel::configureSlider(juce::Slider& s, juce::Label& l,
                                          const juce::String& name,
                                          double min, double max)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 40, 16);
    s.setRange(min, max, 1.0);
    s.setColour(juce::Slider::rotarySliderFillColourId,   TempeColours::highlight);
    s.setColour(juce::Slider::rotarySliderOutlineColourId, TempeColours::accent);
    s.setColour(juce::Slider::textBoxTextColourId,         TempeColours::text);
    s.setColour(juce::Slider::textBoxBackgroundColourId,   TempeColours::panelBg);
    addAndMakeVisible(s);

    l.setText(name, juce::dontSendNotification);
    l.setJustificationType(juce::Justification::centred);
    l.setColour(juce::Label::textColourId, TempeColours::textDim);
    addAndMakeVisible(l);
}

void ProgramEditorPanel::paint(juce::Graphics& g)
{
    g.fillAll(TempeColours::panelBg);

    if (m_program.keygroups.empty()) {
        g.setColour(TempeColours::textDim);
        g.setFont(14.0f);
        g.drawText("Double-click a program in the Explorer to load it here.",
                   getLocalBounds().reduced(20).withTrimmedTop(40),
                   juce::Justification::centredTop);
        return;
    }

    // Section dividers
    g.setColour(TempeColours::accent);
    const int divY1 = 90, divY2 = 160, divY3 = 310;
    auto drawDivider = [&](int y) {
        g.drawLine(16.0f, (float)y, (float)getWidth() - 16.0f, (float)y, 1.0f);
    };
    drawDivider(divY1);
    drawDivider(divY2);
    drawDivider(divY3);
}

void ProgramEditorPanel::resized()
{
    auto area = getLocalBounds().reduced(16);

    // Header row
    auto header = area.removeFromTop(28);
    m_programNameLabel.setBounds(header.removeFromLeft(80));
    m_programName.setBounds(header.removeFromLeft(200));
    header.removeFromLeft(20);
    m_keygroupCountLabel.setBounds(header.removeFromLeft(90));
    m_keygroupCount.setBounds(header.removeFromLeft(40));
    area.removeFromTop(6);

    // Keygroup selector
    auto kgRow = area.removeFromTop(28);
    m_kgLabel.setBounds(kgRow.removeFromLeft(130));
    m_kgSelector.setBounds(kgRow.removeFromLeft(180));
    area.removeFromTop(8);

    // Filter section
    m_filterLabel.setBounds(area.removeFromTop(20));
    area.removeFromTop(4);
    auto filterRow = area.removeFromTop(80);
    const int dialW = 80;
    m_cutoffSlider.setBounds(filterRow.removeFromLeft(dialW));
    m_cutoffLabel.setBounds(m_cutoffSlider.getBounds().withHeight(16).translated(0, 80));
    filterRow.removeFromLeft(8);
    m_resonanceSlider.setBounds(filterRow.removeFromLeft(dialW));
    m_resonanceLabel.setBounds(m_resonanceSlider.getBounds().withHeight(16).translated(0, 80));
    area.removeFromTop(24);

    // Amp envelope
    m_ampEnvLabel.setBounds(area.removeFromTop(20));
    area.removeFromTop(4);
    auto ampRow = area.removeFromTop(80);
    for (auto* s : { &m_ampAttack, &m_ampDecay, &m_ampSustain, &m_ampRelease }) {
        s->setBounds(ampRow.removeFromLeft(dialW));
        ampRow.removeFromLeft(4);
    }
    area.removeFromTop(24);

    // Filter envelope
    m_fltEnvLabel.setBounds(area.removeFromTop(20));
    area.removeFromTop(4);
    auto fltRow = area.removeFromTop(80);
    for (auto* s : { &m_fltAttack, &m_fltDecay, &m_fltSustain, &m_fltRelease }) {
        s->setBounds(fltRow.removeFromLeft(dialW));
        fltRow.removeFromLeft(4);
    }
}

void ProgramEditorPanel::onProgramLoaded(const AkaiProgram& program)
{
    m_program = program;
    m_programName.setText(juce::String(program.name), juce::dontSendNotification);
    m_keygroupCount.setText(juce::String((int)program.keygroups.size()),
                             juce::dontSendNotification);
    populateKeygroupSelector();
    if (!program.keygroups.empty())
        loadKeygroup(0);
    repaint();
}

void ProgramEditorPanel::populateKeygroupSelector()
{
    m_kgSelector.clear(juce::dontSendNotification);
    for (int i = 0; i < (int)m_program.keygroups.size(); i++) {
        const auto& kg = m_program.keygroups[i];
        m_kgSelector.addItem("KG " + juce::String(i + 1) + "  " +
                              juce::String(kg.keyLowName()) + "–" +
                              juce::String(kg.keyHighName()),
                              i + 1);
    }
    if (!m_program.keygroups.empty())
        m_kgSelector.setSelectedItemIndex(0, juce::dontSendNotification);
}

void ProgramEditorPanel::loadKeygroup(int index)
{
    if (index < 0 || index >= (int)m_program.keygroups.size()) return;
    const auto& kg = m_program.keygroups[index];

    m_cutoffSlider.setValue(kg.filter.frequency, juce::dontSendNotification);
    m_resonanceSlider.setValue(kg.filter.resonance, juce::dontSendNotification);

    m_ampAttack.setValue(kg.envelope1.attack,   juce::dontSendNotification);
    m_ampDecay.setValue(kg.envelope1.decay,     juce::dontSendNotification);
    m_ampSustain.setValue(kg.envelope1.sustain, juce::dontSendNotification);
    m_ampRelease.setValue(kg.envelope1.release, juce::dontSendNotification);

    m_fltAttack.setValue(kg.envelope2.attack,   juce::dontSendNotification);
    m_fltDecay.setValue(kg.envelope2.decay,     juce::dontSendNotification);
    m_fltSustain.setValue(kg.envelope2.sustain, juce::dontSendNotification);
    m_fltRelease.setValue(kg.envelope2.release, juce::dontSendNotification);
}

// ═════════════════════════════════════════════════════════════
// WaveEditorPanel
// ═════════════════════════════════════════════════════════════

WaveEditorPanel::WaveEditorPanel(TempeAudioProcessor& p)
    : m_processor(p)
{
    auto setup = [this](juce::Label& l) {
        l.setColour(juce::Label::textColourId, TempeColours::textDim);
        addAndMakeVisible(l);
    };
    setup(m_nameLabel);
    setup(m_rateLabel);
    setup(m_lengthLabel);
    setup(m_loopLabel);
}

void WaveEditorPanel::paint(juce::Graphics& g)
{
    g.fillAll(TempeColours::panelBg);

    if (!m_hasSample) {
        g.setColour(TempeColours::textDim);
        g.setFont(14.0f);
        g.drawText("Double-click a sample in the Explorer to preview it here.\n"
                   "(Right-click → Export as WAV to save to disk.)",
                   getLocalBounds().reduced(20).withTrimmedTop(40),
                   juce::Justification::centredTop);
        return;
    }

    // ── Draw waveform ────────────────────────────────────────
    const int w = m_waveArea.getWidth();
    const int h = m_waveArea.getHeight();
    const int cx = m_waveArea.getCentreY();

    g.setColour(TempeColours::accent.darker(0.3f));
    g.fillRect(m_waveArea);

    if (!m_pcm.empty() && w > 0) {
        g.setColour(TempeColours::waveform);

        juce::Path wavePath;
        const float samplesPerPixel = (float)m_pcm.size() / (float)w;

        for (int px = 0; px < w; px++) {
            const int startSample = (int)(px * samplesPerPixel);
            const int endSample   = std::min((int)((px + 1) * samplesPerPixel),
                                             (int)m_pcm.size() - 1);

            int16_t peak = 0;
            for (int s = startSample; s <= endSample; s++)
                peak = (int16_t)std::max((int)std::abs(m_pcm[s]), (int)std::abs(peak));

            const float normPeak = (float)peak / 32768.0f;
            const float pyTop    = cx - normPeak * (h * 0.5f);
            const float pyBot    = cx + normPeak * (h * 0.5f);

            const float x = (float)(m_waveArea.getX() + px);
            wavePath.addLineSegment({ x, pyTop, x, pyBot }, 1.0f);
        }

        g.fillPath(wavePath);

        // Draw loop points
        for (int i = 0; i < (int)m_header.activeLoopCount; i++) {
            const auto& lp = m_header.loopPoints[i];
            if (!lp.isActive) continue;

            const float loopStartX = m_waveArea.getX() +
                (float)lp.startSample / (float)m_pcm.size() * w;

            g.setColour(TempeColours::loopPoint);
            g.drawLine(loopStartX, (float)m_waveArea.getY(),
                       loopStartX, (float)m_waveArea.getBottom(), 1.5f);
        }

        // Centre line
        g.setColour(TempeColours::accent);
        g.drawHorizontalLine(cx, (float)m_waveArea.getX(),
                                 (float)m_waveArea.getRight());
    }
}

void WaveEditorPanel::resized()
{
    auto area = getLocalBounds().reduced(12);

    auto infoRow = area.removeFromTop(24);
    m_nameLabel.setBounds(infoRow.removeFromLeft(200));
    m_rateLabel.setBounds(infoRow.removeFromLeft(120));
    m_lengthLabel.setBounds(infoRow.removeFromLeft(140));
    m_loopLabel.setBounds(infoRow);

    area.removeFromTop(6);
    m_waveArea = area;
}

void WaveEditorPanel::loadSample(const std::vector<int16_t>& pcm,
                                  const AkaiSampleHeader& header)
{
    m_pcm      = pcm;
    m_header   = header;
    m_hasSample = true;

    m_nameLabel.setText("Name: " + juce::String(header.name),
                         juce::dontSendNotification);
    m_rateLabel.setText(juce::String(header.sampleRate) + " Hz",
                         juce::dontSendNotification);

    const double secs = header.durationSeconds();
    m_lengthLabel.setText(juce::String(secs, 3) + " s  (" +
                           juce::String((int)header.totalSamples) + " frames)",
                           juce::dontSendNotification);
    m_loopLabel.setText(juce::String((int)header.activeLoopCount) + " loop(s)",
                         juce::dontSendNotification);
    repaint();
}

// ═════════════════════════════════════════════════════════════
// TempeStatusBar
// ═════════════════════════════════════════════════════════════

TempeStatusBar::TempeStatusBar()
{
    m_label.setColour(juce::Label::textColourId, TempeColours::textDim);
    m_label.setFont(juce::Font(juce::FontOptions{}.withHeight(12.0f)));
    addAndMakeVisible(m_label);
}

void TempeStatusBar::paint(juce::Graphics& g)
{
    g.fillAll(m_isError ? TempeColours::statusError : TempeColours::statusBar);
    g.setColour(TempeColours::accent);
    g.drawLine(0.0f, 0.0f, (float)getWidth(), 0.0f, 1.0f);
}

void TempeStatusBar::resized()
{
    m_label.setBounds(getLocalBounds().reduced(8, 0));
}

void TempeStatusBar::setStatus(const juce::String& text)
{
    m_isError = false;
    m_label.setColour(juce::Label::textColourId, TempeColours::textDim);
    m_label.setText(text, juce::dontSendNotification);
    repaint();
}

void TempeStatusBar::setError(const juce::String& text)
{
    m_isError = true;
    m_label.setColour(juce::Label::textColourId, juce::Colours::white);
    m_label.setText("[Error] " + text, juce::dontSendNotification);
    repaint();
}
