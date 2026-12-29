// Spectrum analyser — 8192-point FFT of the mid signal, log frequency, +4.5 dB/oct tilt, falling ballistics.
#include "MeterContract.h"
#include "DspHelpers.h"
#include "Theme.h"

namespace tera
{

class Spectrum : public Meter
{
public:
    void prepare (double sr) override { sampleRate = sr; }

    void consume (const AudioView& a) override
    {
        if (a.numSamples == 0) return;
        for (int i = 0; i < a.numSamples; ++i)
            analyser.push (mid (a.left[i], a.right[i]));
        analyser.compute();
        dt = (float) a.numSamples / (float) a.sampleRate;
        fresh = true;
    }

    void paint (juce::Graphics& g, juce::Rectangle<float> r) override
    {
        const int w = juce::jmax (2, (int) r.getWidth());
        if ((int) display.size() != w) display.assign ((size_t) w, minDb);

        // grid
        g.setFont (theme::font (9.0f));
        for (float f : { 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f })
        {
            const float x = r.getX() + xForLogFreq (f) * r.getWidth();
            g.setColour (theme::grid);
            g.drawVerticalLine ((int) x, r.getY(), r.getBottom());
            g.setColour (theme::textDim);
            g.drawText (f >= 1000 ? juce::String (f / 1000, 0) + "k" : juce::String ((int) f),
                        juce::Rectangle<float> (x + 2, r.getBottom() - 11, 30, 10), juce::Justification::left);
        }

        // spectrum → per-pixel values with tilt and fall
        const float binHz = analyser.binHz (sampleRate);
        juce::Path fill, line;
        for (int x = 0; x < w; ++x)
        {
            const float f0 = logFreqForX (((float) x - 0.5f) / (float) w);
            const float f1 = logFreqForX (((float) x + 0.5f) / (float) w);
            float db = analyser.sampleRange (f0 / binHz, f1 / binHz)
                       + slopeDbPerOct * std::log2 (0.5f * (f0 + f1) / 1000.0f);

            auto& d = display[(size_t) x];
            d = fresh ? juce::jmax (db, d - fallDbPerSec * dt) : d;

            const float y = juce::jmap (juce::jlimit (minDb, maxDb, d), minDb, maxDb, r.getBottom(), r.getY());
            const float px = r.getX() + (float) x;
            if (x == 0) { line.startNewSubPath (px, y); fill.startNewSubPath (px, r.getBottom()); }
            line.lineTo (px, y);
            fill.lineTo (px, y);
        }
        fresh = false;
        fill.lineTo (r.getRight(), r.getBottom());
        fill.closeSubPath();

        g.setGradientFill (juce::ColourGradient (theme::accent.withAlpha (0.35f), r.getX(), r.getY(),
                                                 theme::accent.withAlpha (0.02f), r.getX(), r.getBottom(), false));
        g.fillPath (fill);
        g.setColour (theme::accent);
        g.strokePath (line, juce::PathStrokeType (1.3f));
    }

    void reset() override { analyser.clear(); std::fill (display.begin(), display.end(), minDb); }

private:
    SpectrumAnalyser analyser { 13 };
    std::vector<float> display;
    double sampleRate = 48000.0;
    float dt = 0.0f;
    bool fresh = false;

    float minDb = -90.0f, maxDb = 0.0f;
    float slopeDbPerOct = 4.5f;
    float fallDbPerSec  = 60.0f;
};

} // namespace tera

TERA_REGISTER_METER (tera::Spectrum, "spectrum", "Spectrum", 480, 220)
