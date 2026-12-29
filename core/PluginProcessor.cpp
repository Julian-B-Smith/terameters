#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace tera
{

Processor::Processor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

bool Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // Pass-through: we only look. Clear any extra outputs.
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    const int numCh = buffer.getNumChannels();
    if (numCh == 0 || buffer.getNumSamples() == 0)
        return;

    const float* l = buffer.getReadPointer (0);
    const float* r = numCh > 1 ? buffer.getReadPointer (1) : l;
    tap.push (l, r, buffer.getNumSamples());
}

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }

void Processor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::ValueTree state ("TERAMETERS");
    state.setProperty ("meters", enabledMeters, nullptr);
    state.setProperty ("w", editorWidth, nullptr);
    state.setProperty ("h", editorHeight, nullptr);
    juce::MemoryOutputStream out (dest, false);
    state.writeToStream (out);
}

void Processor::setStateInformation (const void* data, int size)
{
    auto state = juce::ValueTree::readFromData (data, (size_t) size);
    if (! state.hasType ("TERAMETERS"))
        return;
    enabledMeters = state.getProperty ("meters", enabledMeters).toString();
    editorWidth   = state.getProperty ("w", editorWidth);
    editorHeight  = state.getProperty ("h", editorHeight);
}

} // namespace tera

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new tera::Processor(); }
