// Stereometer — goniometer (mid up, side across) with auto-gain, plus a phase-correlation bar.
#include "MeterContract.h"
#include "DspHelpers.h"
#include "Theme.h"

namespace tera
{

class Stereometer : public Meter
{
public:
    void consume (const AudioView& a) override
    {
        if (a.numSamples == 0) return;
        double lr = 0, ll = 0, rr = 0;
        float pk = 0;
        for (int i = 0; i < a.numSamples; ++i)
        {
            const float l = a.left[i], r = a.right[i];
            histL.push (l); histR.push (r);
            lr += (double) l * r; ll += (double) l * l; rr += (double) r * r;
            pk = juce::jmax (pk, std::abs (l), std::abs (r));
        }
        const double denom = std::sqrt (ll * rr);
        const float c = denom > 1e-12 ? (float) (lr / denom) : 0.0f;
        correlation += 0.15f * (c - correlation);
        peak = juce::jmax (pk, peak * 0.97f);
    }

    void paint (juce::Graphics& g, juce::Rectangle<float> r) override
    {
        auto corrArea = r.removeFromBottom (16.0f);
        const float size = juce::jmin (r.getWidth(), r.getHeight());
        auto sq = r.withSizeKeepingCentre (size, size);
        const auto c = sq.getCentre();
        const float rad = size * 0.5f;

        // guides: L/R diagonals, M/S axes
        g.setColour (theme::grid);
        g.drawLine (c.x - rad, c.y - rad, c.x + rad, c.y + rad);
        g.drawLine (c.x + rad, c.y - rad, c.x - rad, c.y + rad);
        g.setColour (theme::gridStrong);
        g.drawLine (c.x, sq.getY(), c.x, sq.getBottom(), 0.5f);
        g.setColour (theme::textDim);
        g.setFont (theme::font (9.0f));
        g.drawText ("L", juce::Rectangle<float> (sq.getX(), sq.getY(), 12, 12), juce::Justification::centred);
        g.drawText ("R", juce::Rectangle<float> (sq.getRight() - 12, sq.getY(), 12, 12), juce::Justification::centred);

        histL.copyLatest (bufL, points);
        histR.copyLatest (bufR, points);
        const float gain = rad * 0.9f / juce::jmax (0.05f, peak);

        g.setColour (theme::accent.withAlpha (0.45f));
        for (int i = 0; i < points; ++i)
        {
            const float l = bufL[(size_t) i], rr = bufR[(size_t) i];
            const float x = c.x + (rr - l) * 0.7071f * gain;
            const float y = c.y - (l + rr) * 0.7071f * gain;
            g.fillRect (x, y, 1.5f, 1.5f);
        }

        // correlation bar, -1 … +1
        corrArea = corrArea.reduced (0, 4);
        g.setColour (theme::background);
        g.fillRect (corrArea);
        g.setColour (theme::grid);
        g.drawVerticalLine ((int) corrArea.getCentreX(), corrArea.getY(), corrArea.getBottom());
        const float x = juce::jmap (correlation, -1.0f, 1.0f, corrArea.getX(), corrArea.getRight());
        g.setColour (correlation < 0 ? theme::hot : theme::accent);
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (x, corrArea.getCentreX()), corrArea.getY(),
                                                                juce::jmax (x, corrArea.getCentreX()), corrArea.getBottom()));
    }

    void reset() override { histL.clear(); histR.clear(); correlation = 0; peak = 0; }

private:
    HistoryBuffer histL { 4096 }, histR { 4096 };
    std::vector<float> bufL, bufR;
    int points = 1536;
    float correlation = 0.0f, peak = 0.0f;
};

} // namespace tera

TERA_REGISTER_METER (tera::Stereometer, "stereo", "Stereometer", 240, 260)
