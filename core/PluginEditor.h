#pragma once

#include "PluginProcessor.h"
#include "MeterContract.h"

namespace tera
{

// Hosts one meter: fills the background, draws the name, routes double-click → reset().
class MeterPane : public juce::Component
{
public:
    MeterPane (const MeterInfo& info, double sampleRate);

    void paint (juce::Graphics&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override { meter->reset(); repaint(); }

    void prepare (double sr) { meter->prepare (sr); }
    void consume (const AudioView& a) { meter->consume (a); }
    const MeterInfo& getInfo() const { return info; }

private:
    const MeterInfo& info;
    std::unique_ptr<Meter> meter;
};

class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void rebuildPanes();
    std::vector<const MeterInfo*> sortedMeters() const;
    bool isSuite() const { return fixedId.isNotEmpty() == false; }

    Processor& proc;
    juce::String fixedId;
    double currentSampleRate = 0.0;

    juce::OwnedArray<juce::TextButton> toggles;   // suite only
    juce::OwnedArray<MeterPane> panes;
    std::vector<float> scratchL, scratchR;

    static constexpr int toolbarHeight = 26;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Editor)
};

} // namespace tera
