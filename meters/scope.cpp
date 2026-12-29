// Oscilloscope — mid signal, triggered on a rising zero crossing so it holds still.
#include "MeterContract.h"
#include "DspHelpers.h"
#include "Theme.h"

namespace tera
{

class Oscilloscope : public Meter
{
public:
    void prepare (double sr) override { sampleRate = sr; }

    void consume (const AudioView& a) override
    {
        for (int i = 0; i < a.numSamples; ++i)
            history.push (mid (a.left[i], a.right[i]));
    }

    void paint (juce::Graphics& g, juce::Rectangle<float> r) override
    {
        const float cy = r.getCentreY(), halfH = r.getHeight() * 0.45f;
        g.setColour (theme::grid);
        g.drawHorizontalLine ((int) cy, r.getX(), r.getRight());

        const int n = juce::jlimit (64, 4096, (int) (sampleRate * windowMs / 1000.0));
        history.copyLatest (view, n * 2);

        // newest rising zero crossing that still leaves a full window after it
        int start = n;
        for (int i = n; i > 0; --i)
            if (view[(size_t) i - 1] < 0.0f && view[(size_t) i] >= 0.0f) { start = i; break; }

        juce::Path p;
        for (int i = 0; i < n; ++i)
        {
            const float x = r.getX() + r.getWidth() * (float) i / (float) (n - 1);
            const float y = cy - juce::jlimit (-1.0f, 1.0f, view[(size_t) (start + i)]) * halfH;
            i == 0 ? p.startNewSubPath (x, y) : p.lineTo (x, y);
        }

        g.setColour (theme::accent.withAlpha (0.18f));
        g.strokePath (p, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (theme::accent);
        g.strokePath (p, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void reset() override { history.clear(); }

private:
    HistoryBuffer history { 16384 };
    std::vector<float> view;
    double sampleRate = 48000.0;
    double windowMs   = 20.0;
};

} // namespace tera

TERA_REGISTER_METER (tera::Oscilloscope, "scope", "Oscilloscope", 360, 200)
