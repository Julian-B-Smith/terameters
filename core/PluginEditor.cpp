#include "PluginEditor.h"
#include "Theme.h"

namespace tera
{

// ---------------------------------------------------------------- MeterPane
MeterPane::MeterPane (const MeterInfo& i, double sampleRate) : info (i), meter (i.create())
{
    setOpaque (true);
    meter->prepare (sampleRate);
}

void MeterPane::paint (juce::Graphics& g)
{
    g.fillAll (theme::panel);
    auto area = getLocalBounds().toFloat().reduced (6.0f);

    g.setColour (theme::textDim);
    g.setFont (theme::font (10.0f));
    g.drawText (info.name.toUpperCase(), area.removeFromTop (12.0f), juce::Justification::topLeft, false);

    juce::Graphics::ScopedSaveState s (g);
    g.reduceClipRegion (area.toNearestInt());
    meter->paint (g, area);
}

// ------------------------------------------------------------------- Editor
Editor::Editor (Processor& p) : AudioProcessorEditor (p), proc (p), fixedId (Processor::fixedMeterId())
{
    currentSampleRate = proc.tap.getSampleRate();

    int w = 0, h = 0;

    if (isSuite())
    {
        if (proc.enabledMeters.isEmpty())
            for (auto* m : sortedMeters())
                if (m->id == "spectrum" || m->id == "scope" || m->id == "loudness")
                    proc.enabledMeters << (proc.enabledMeters.isEmpty() ? "" : ",") << m->id;

        for (auto* m : sortedMeters())
        {
            auto* b = toggles.add (new juce::TextButton (m->name));
            b->setClickingTogglesState (true);
            b->setToggleState (juce::StringArray::fromTokens (proc.enabledMeters, ",", "").contains (m->id),
                               juce::dontSendNotification);
            b->setColour (juce::TextButton::buttonColourId, theme::panel);
            b->setColour (juce::TextButton::buttonOnColourId, theme::accent.withAlpha (0.25f));
            b->setColour (juce::TextButton::textColourOffId, theme::textDim);
            b->setColour (juce::TextButton::textColourOnId, theme::text);
            b->onClick = [this] { rebuildPanes(); };
            addAndMakeVisible (b);
        }
        w = 900; h = 300;
    }
    else if (auto* info = findMeter (fixedId))
    {
        w = info->defaultWidth;
        h = info->defaultHeight;
    }

    rebuildPanes();

    setResizable (true, true);
    setResizeLimits (160, 100, 4000, 3000);
    setSize (proc.editorWidth  > 0 ? proc.editorWidth  : juce::jmax (w, 200),
             proc.editorHeight > 0 ? proc.editorHeight : juce::jmax (h, 120));

    startTimerHz (60);
}

Editor::~Editor() { stopTimer(); }

std::vector<const MeterInfo*> Editor::sortedMeters() const
{
    std::vector<const MeterInfo*> out;
    for (auto& m : meterRegistry())
        out.push_back (&m);
    std::sort (out.begin(), out.end(), [] (auto* a, auto* b) { return a->name < b->name; });
    return out;
}

void Editor::rebuildPanes()
{
    panes.clear();

    if (isSuite())
    {
        juce::StringArray ids;
        auto metas = sortedMeters();
        for (size_t i = 0; i < metas.size(); ++i)
            if (toggles[(int) i]->getToggleState())
            {
                ids.add (metas[i]->id);
                addAndMakeVisible (panes.add (new MeterPane (*metas[i], currentSampleRate)));
            }
        proc.enabledMeters = ids.joinIntoString (",");
    }
    else if (auto* info = findMeter (fixedId))
    {
        addAndMakeVisible (panes.add (new MeterPane (*info, currentSampleRate)));
    }

    resized();
}

void Editor::paint (juce::Graphics& g)
{
    g.fillAll (theme::background);
    if (panes.isEmpty())
    {
        g.setColour (theme::textDim);
        g.setFont (theme::font (12.0f));
        g.drawText (isSuite() ? "pick a meter" : "unknown meter id: " + fixedId,
                    getLocalBounds(), juce::Justification::centred);
    }
}

void Editor::resized()
{
    proc.editorWidth  = getWidth();
    proc.editorHeight = getHeight();

    auto area = getLocalBounds();

    if (isSuite())
    {
        auto bar = area.removeFromTop (toolbarHeight).reduced (2);
        const int bw = toggles.isEmpty() ? 0 : juce::jmin (110, bar.getWidth() / toggles.size());
        for (auto* b : toggles)
            b->setBounds (bar.removeFromLeft (bw).reduced (1));
    }

    const int n = panes.size();
    if (n == 0) return;

    // Grid that roughly keeps panes near a 16:10 aspect.
    const float aspect = (float) area.getWidth() / (float) juce::jmax (1, area.getHeight());
    const int cols = juce::jlimit (1, n, (int) std::round (std::sqrt ((float) n * aspect / 1.6f)));
    const int rows = (n + cols - 1) / cols;

    const int cellW = area.getWidth() / cols, cellH = area.getHeight() / rows;
    for (int i = 0; i < n; ++i)
    {
        const int r = i / cols, c = i % cols;
        panes[i]->setBounds (juce::Rectangle<int> (area.getX() + c * cellW, area.getY() + r * cellH, cellW, cellH).reduced (1));
    }
}

void Editor::timerCallback()
{
    const double sr = proc.tap.getSampleRate();
    if (std::abs (sr - currentSampleRate) > 0.5)
    {
        currentSampleRate = sr;
        for (auto* p : panes)
            p->prepare (sr);
    }

    const int n = proc.tap.pull (scratchL, scratchR);
    const AudioView view { scratchL.data(), scratchR.data(), n, sr };

    for (auto* p : panes)
    {
        p->consume (view);
        p->repaint();
    }
}

} // namespace tera
