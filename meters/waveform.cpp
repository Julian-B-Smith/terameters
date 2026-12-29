// Scrolling waveform — min/max history, each column tinted by its low/mid/high energy.
#include "MeterContract.h"
#include "DspHelpers.h"
#include "Theme.h"

namespace tera
{

class Waveform : public Meter
{
public:
    void prepare (double sr) override
    {
        sampleRate = sr;
        samplesPerColumn = juce::jmax (1, (int) (sr / columnsPerSecond));
        lpLowCoef  = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 250.0f  / (float) sr);
        lpHighCoef = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 2500.0f / (float) sr);
    }

    void consume (const AudioView& a) override
    {
        for (int i = 0; i < a.numSamples; ++i)
        {
            const float x = mid (a.left[i], a.right[i]);
            lowState  += lpLowCoef  * (x - lowState);
            highState += lpHighCoef * (x - highState);
            const float lo = lowState, hi = x - highState, md = x - lo - hi;

            acc.mn = juce::jmin (acc.mn, x);
            acc.mx = juce::jmax (acc.mx, x);
            acc.lo += lo * lo; acc.md += md * md; acc.hi += hi * hi;

            if (++count >= samplesPerColumn)
            {
                columns[(size_t) writeCol] = acc;
                writeCol = (writeCol + 1) % (int) columns.size();
                acc = {};
                count = 0;
            }
        }
    }

    void paint (juce::Graphics& g, juce::Rectangle<float> r) override
    {
        const float cy = r.getCentreY(), halfH = r.getHeight() * 0.48f;
        g.setColour (theme::grid);
        g.drawHorizontalLine ((int) cy, r.getX(), r.getRight());

        const int visible = (int) (secondsVisible * columnsPerSecond);
        const float colW = r.getWidth() / (float) visible;

        for (int i = 0; i < visible; ++i)
        {
            int idx = writeCol - visible + i;
            while (idx < 0) idx += (int) columns.size();
            const auto& c = columns[(size_t) idx];
            if (c.mx < c.mn) continue; // empty

            const float lo = std::sqrt (c.lo), md = std::sqrt (c.md), hi = std::sqrt (c.hi);
            const float m = juce::jmax (lo, md, hi, 1.0e-9f);
            const auto col = juce::Colour::fromFloatRGBA (0.25f + 0.75f * lo / m,
                                                          0.25f + 0.75f * md / m,
                                                          0.30f + 0.70f * hi / m, 1.0f);

            const float x  = r.getX() + (float) i * colW;
            const float y0 = cy - juce::jlimit (-1.0f, 1.0f, c.mx) * halfH;
            const float y1 = cy - juce::jlimit (-1.0f, 1.0f, c.mn) * halfH;
            g.setColour (col);
            g.fillRect (x, y0, colW + 0.5f, juce::jmax (1.0f, y1 - y0));
        }
    }

    void reset() override { std::fill (columns.begin(), columns.end(), Column {}); }

private:
    struct Column { float mn = 1.0f, mx = -1.0f, lo = 0, md = 0, hi = 0; };

    std::vector<Column> columns = std::vector<Column> (2048);
    Column acc;
    int writeCol = 0, count = 0, samplesPerColumn = 600;
    double sampleRate = 48000.0;
    float columnsPerSecond = 80.0f, secondsVisible = 6.0f;
    float lpLowCoef = 0.03f, lpHighCoef = 0.3f, lowState = 0.0f, highState = 0.0f;
};

} // namespace tera

TERA_REGISTER_METER (tera::Waveform, "waveform", "Waveform", 480, 160)
