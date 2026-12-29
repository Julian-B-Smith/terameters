#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "AudioTap.h"

#ifndef TERAMETERS_FIXED_METER
 #define TERAMETERS_FIXED_METER ""   // "" = suite build (all meters, user picks)
#endif

namespace tera
{

class Processor : public juce::AudioProcessor
{
public:
    Processor();

    void prepareToPlay (double sampleRate, int) override { tap.setSampleRate (sampleRate); }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    AudioTap tap;

    // UI state (message thread). Suite: comma-separated enabled meter ids.
    juce::String enabledMeters;
    int editorWidth = 0, editorHeight = 0;

    static juce::String fixedMeterId() { return TERAMETERS_FIXED_METER; }
};

} // namespace tera
