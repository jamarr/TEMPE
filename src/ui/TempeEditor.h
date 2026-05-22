#pragma once

// TempeEditor.h
// Main plugin UI for TEMPE. Tabbed layout:
//
//   [Connection]  [Explorer]  [Program Editor]  [Wave Editor]
//
// All SCSI work happens on the processor's background thread.
// The editor only touches UI components on the message thread.

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "TempeAudioProcessor.h"
#include "AkaiStructs.h"

// ── Forward declarations ──────────────────────────────────────

class ConnectionPanel;
class ExplorerPanel;
class ProgramEditorPanel;
class WaveEditorPanel;
class TempeStatusBar;

// ── TempeEditor ────────────────────────────────────────────────

class TempeEditor  : public juce::AudioProcessorEditor
{
public:
    explicit TempeEditor(TempeAudioProcessor& processor);
    ~TempeEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    TempeAudioProcessor& m_processor;

    juce::TabbedComponent m_tabs { juce::TabbedButtonBar::TabsAtTop };

    std::unique_ptr<ConnectionPanel>     m_connectionPanel;
    std::unique_ptr<ExplorerPanel>       m_explorerPanel;
    std::unique_ptr<ProgramEditorPanel>  m_programPanel;
    std::unique_ptr<WaveEditorPanel>     m_wavePanel;
    std::unique_ptr<TempeStatusBar>       m_statusBar;

    void setupCallbacks();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TempeEditor)
};

// ─────────────────────────────────────────────────────────────
// ConnectionPanel
// Scan for SCSI devices, pick one, connect/disconnect.
// ─────────────────────────────────────────────────────────────

class ConnectionPanel : public juce::Component
{
public:
    explicit ConnectionPanel(TempeAudioProcessor& p);

    void paint(juce::Graphics& g) override;
    void resized() override;

    // Called by TempeEditor when device list or state changes
    void onDevicesFound(const std::vector<AkaiDeviceInfo>& devices);
    void onConnectionStateChanged(TempeConnectionState state,
                                   const std::string& message);

private:
    TempeAudioProcessor& m_processor;

    juce::Label         m_deviceListLabel;
    juce::ListBox       m_deviceList;
    juce::TextButton    m_scanButton   { "Scan for Samplers" };
    juce::TextButton    m_connectButton{ "Connect" };
    juce::TextButton    m_disconnectButton{ "Disconnect" };
    juce::Label         m_statusLabel;
    juce::Label         m_deviceInfoLabel;

    std::vector<AkaiDeviceInfo> m_devices;

    // ListBox model embedded as a nested class
    struct DeviceListModel : public juce::ListBoxModel {
        ConnectionPanel* owner = nullptr;
        int getNumRows() override;
        void paintListBoxItem(int row, juce::Graphics& g,
                              int w, int h, bool selected) override;
    } m_listModel;

    void updateButtonState();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ConnectionPanel)
};

// ─────────────────────────────────────────────────────────────
// ExplorerPanel
// Browse the sampler filesystem: Partitions → Volumes → Files.
// Double-click a program to load it; right-click a sample to export.
// ─────────────────────────────────────────────────────────────

class ExplorerPanel : public juce::Component,
                      private juce::TreeViewItem   // root item only; children inline
{
public:
    explicit ExplorerPanel(TempeAudioProcessor& p);
    ~ExplorerPanel() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void onPartitionsLoaded(const std::vector<AkaiPartition>& partitions);

private:
    TempeAudioProcessor& m_processor;

    juce::TextButton    m_loadButton { "Load Disk" };
    juce::TreeView      m_tree;

    // Root tree item that owns the partition subtree
    std::unique_ptr<juce::TreeViewItem> m_rootItem;

    // Prevent pure-virtual compiler errors — ExplorerPanel is not itself a tree item
    bool mightContainSubItems() override { return false; }
    juce::String getUniqueName() const override { return "root"; }

    void rebuildTree(const std::vector<AkaiPartition>& partitions);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ExplorerPanel)
};

// ─────────────────────────────────────────────────────────────
// AdsrCurveComponent
// Draws a live ADSR envelope shape. Call setValues() to update.
// ─────────────────────────────────────────────────────────────

class AdsrCurveComponent : public juce::Component
{
public:
    AdsrCurveComponent() = default;
    void setValues(double a, double d, double s, double r)
    {
        m_a = a; m_d = d; m_s = s; m_r = r;
        repaint();
    }
    void paint(juce::Graphics& g) override;

    juce::Colour lineColour { 0xFF00C896 };

private:
    double m_a = 5, m_d = 50, m_s = 99, m_r = 45;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AdsrCurveComponent)
};

// ─────────────────────────────────────────────────────────────
// VelocityZoneComponent
// Horizontal bar showing up to 4 velocity zones with sample names.
// ─────────────────────────────────────────────────────────────

class VelocityZoneComponent : public juce::Component
{
public:
    VelocityZoneComponent() = default;
    void setZones(const std::array<AkaiVelocityZone, 4>& zones, uint8_t count)
    {
        m_zones = zones;
        m_count = count;
        repaint();
    }
    void paint(juce::Graphics& g) override;

private:
    std::array<AkaiVelocityZone, 4> m_zones {};
    uint8_t                          m_count = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VelocityZoneComponent)
};

// ─────────────────────────────────────────────────────────────
// ProgramEditorPanel
// Keygroup list, per-keygroup filter/envelope controls.
// ─────────────────────────────────────────────────────────────

class ProgramEditorPanel : public juce::Component
{
public:
    explicit ProgramEditorPanel(TempeAudioProcessor& p);

    void paint(juce::Graphics& g) override;
    void resized() override;

    void onProgramLoaded(const AkaiProgram& program);

private:
    TempeAudioProcessor& m_processor;

    // Program header fields
    juce::Label      m_programNameLabel;
    juce::Label      m_programName;
    juce::Label      m_keygroupCountLabel;
    juce::Label      m_keygroupCount;

    // Keygroup selector
    juce::Label      m_kgLabel;
    juce::ComboBox   m_kgSelector;

    // Filter section
    juce::Label      m_filterLabel;
    juce::Label      m_filterTypeLabel;
    juce::ComboBox   m_filterTypeBox;
    juce::Slider     m_cutoffSlider;
    juce::Label      m_cutoffLabel;
    juce::Slider     m_resonanceSlider;
    juce::Label      m_resonanceLabel;

    // Amplitude envelope
    juce::Label           m_ampEnvLabel;
    AdsrCurveComponent    m_ampCurve;
    juce::Slider          m_ampAttack, m_ampDecay, m_ampSustain, m_ampRelease;
    juce::Label           m_ampAttackLabel, m_ampDecayLabel,
                          m_ampSustainLabel, m_ampReleaseLabel;

    // Filter envelope
    juce::Label           m_fltEnvLabel;
    AdsrCurveComponent    m_fltCurve;
    juce::Slider          m_fltAttack, m_fltDecay, m_fltSustain, m_fltRelease;
    juce::Label           m_fltAttackLabel, m_fltDecayLabel,
                          m_fltSustainLabel, m_fltReleaseLabel;

    // Velocity zones
    juce::Label           m_velZonesLabel;
    VelocityZoneComponent m_velZones;

    // LFO 1 (program-level)
    juce::Label      m_lfoLabel;
    juce::Label      m_lfoWaveLabel;
    juce::ComboBox   m_lfoWaveBox;
    juce::Slider     m_lfoSpeed, m_lfoDepth, m_lfoDelay;
    juce::Label      m_lfoSpeedLabel, m_lfoDepthLabel, m_lfoDelayLabel;

    // Output routing (program-level)
    juce::Label      m_outputLabel;
    juce::Label      m_outBusLabel;
    juce::ComboBox   m_outBusBox;
    juce::Slider     m_outLevel, m_outPan, m_outFx;
    juce::Label      m_outLevelLabel, m_outPanLabel, m_outFxLabel;

    AkaiProgram      m_program;

    void populateKeygroupSelector();
    void loadKeygroup(int index);
    void configureSlider(juce::Slider& s, juce::Label& l,
                         const juce::String& name, double min, double max);
    void configureHSlider(juce::Slider& s, juce::Label& l,
                          const juce::String& name, double min, double max);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ProgramEditorPanel)
};

// ─────────────────────────────────────────────────────────────
// WaveEditorPanel
// Waveform display + loop-point editor for a loaded sample.
// Phase 1: display only (no in-place editing yet).
// ─────────────────────────────────────────────────────────────

class WaveEditorPanel : public juce::Component
{
public:
    explicit WaveEditorPanel(TempeAudioProcessor& p);

    void paint(juce::Graphics& g) override;
    void resized() override;

    void loadSample(const std::vector<int16_t>& pcm,
                    const AkaiSampleHeader& header);

private:
    TempeAudioProcessor& m_processor;

    std::vector<int16_t>  m_pcm;
    AkaiSampleHeader      m_header;
    bool                  m_hasSample = false;

    // Waveform display area (painted in paint())
    juce::Rectangle<int>  m_waveArea;

    // Sample info labels
    juce::Label m_nameLabel, m_rateLabel, m_lengthLabel, m_loopLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveEditorPanel)
};

// ─────────────────────────────────────────────────────────────
// TempeStatusBar
// One-line status message at the bottom of the editor.
// ─────────────────────────────────────────────────────────────

class TempeStatusBar : public juce::Component
{
public:
    TempeStatusBar();

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setStatus(const juce::String& text);
    void setError(const juce::String& text);

private:
    juce::Label  m_label;
    bool         m_isError = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TempeStatusBar)
};
