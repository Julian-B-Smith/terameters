// Loudness — BS.1770 K-weighted momentary (400 ms), short-term (3 s) and gated integrated LUFS,
// plus per-channel sample peak with hold. Double-click resets integrated + max.
#include "MeterContract.h"
#include "Theme.h"
#include <deque>

namespace tera
{

class Loudness : public Meter
{
public:
    void prepare (double sr) override
    {
        sampleRate = sr;
        blockLen = juce::jmax (1, (int) std::round (sr * 0.01)); // 10 ms blocks
        designKWeighting (sr);
        reset();
    }

    void consume (const AudioView& a) override
    {
        float pkL = 0, pkR = 0;
        for (int i = 0; i < a.numSamples; ++i)
        {
            const double l = a.left[i], r = a.right[i];
            pkL = juce::jmax (pkL, std::abs ((float) l));
            pkR = juce::jmax (pkR, std::abs ((float) r));

            const double kl = kL.process (l), kr = kR.process (r);
            blockSum += kl * kl + kr * kr;

            if (++blockCount >= blockLen)
                finishBlock();
        }

        const float dt = (float) a.numSamples / (float) sampleRate;
        updatePeak (peakDb[0], pkL, dt);
        updatePeak (peakDb[1], pkR, dt);
        maxPeakDb = juce::jmax (maxPeakDb, peakDb[0], peakDb[1]);
    }

    void paint (juce::Graphics& g, juce::Rectangle<float> r) override
    {
        auto bars = r.removeFromLeft (juce::jmin (150.0f, r.getWidth() * 0.45f));
        const float bw = bars.getWidth() / 4.0f;

        drawBar (g, bars.removeFromLeft (bw).reduced (3, 0), peakDb[0], "L");
        drawBar (g, bars.removeFromLeft (bw).reduced (3, 0), peakDb[1], "R");
        drawBar (g, bars.removeFromLeft (bw).reduced (3, 0), (float) momentary, "M");
        drawBar (g, bars.removeFromLeft (bw).reduced (3, 0), (float) shortTerm, "S");

        r.removeFromLeft (10.0f);
        const float rowH = juce::jmin (34.0f, r.getHeight() / 4.0f);
        drawReadout (g, r.removeFromTop (rowH), "MOMENTARY",  momentary,  "LUFS");
        drawReadout (g, r.removeFromTop (rowH), "SHORT-TERM", shortTerm,  "LUFS");
        drawReadout (g, r.removeFromTop (rowH), "INTEGRATED", integrated, "LUFS");
        drawReadout (g, r.removeFromTop (rowH), "PEAK MAX",   maxPeakDb,  "dBFS");
    }

    void reset() override
    {
        kL.clear(); kR.clear();
        blocks.clear(); gating.clear();
        blockSum = 0; blockCount = 0; blocksSinceGate = 0;
        momentary = shortTerm = integrated = floorDb;
        peakDb[0] = peakDb[1] = maxPeakDb = floorDb;
    }

private:
    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        double process (double x) noexcept
        {
            const double y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
        void clear() { z1 = z2 = 0; }
    };
    struct KWeight
    {
        Biquad shelf, hp;
        double process (double x) noexcept { return hp.process (shelf.process (x)); }
        void clear() { shelf.clear(); hp.clear(); }
    };

    void designKWeighting (double fs)
    {
        // libebur128's sample-rate-independent formulation of the BS.1770 pre-filter + RLB high-pass.
        Biquad shelf, hp;
        {
            const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
            const double K = std::tan (juce::MathConstants<double>::pi * f0 / fs);
            const double Vh = std::pow (10.0, G / 20.0), Vb = std::pow (Vh, 0.4996667741545416);
            const double a0 = 1.0 + K / Q + K * K;
            shelf.b0 = (Vh + Vb * K / Q + K * K) / a0;
            shelf.b1 = 2.0 * (K * K - Vh) / a0;
            shelf.b2 = (Vh - Vb * K / Q + K * K) / a0;
            shelf.a1 = 2.0 * (K * K - 1.0) / a0;
            shelf.a2 = (1.0 - K / Q + K * K) / a0;
        }
        {
            const double f0 = 38.13547087602444, Q = 0.5003270373238773;
            const double K = std::tan (juce::MathConstants<double>::pi * f0 / fs);
            const double a0 = 1.0 + K / Q + K * K;
            hp.b0 = 1.0; hp.b1 = -2.0; hp.b2 = 1.0;
            hp.a1 = 2.0 * (K * K - 1.0) / a0;
            hp.a2 = (1.0 - K / Q + K * K) / a0;
        }
        kL.shelf = kR.shelf = shelf;
        kL.hp    = kR.hp    = hp;
    }

    static double lufs (double meanSquare) { return meanSquare > 1e-12 ? -0.691 + 10.0 * std::log10 (meanSquare) : -120.0; }

    double meanOfLast (int n) const
    {
        n = juce::jmin (n, (int) blocks.size());
        if (n == 0) return 0.0;
        double s = 0;
        for (int i = (int) blocks.size() - n; i < (int) blocks.size(); ++i) s += blocks[(size_t) i];
        return s / n;
    }

    void finishBlock()
    {
        blocks.push_back (blockSum / blockLen);
        if (blocks.size() > 300) blocks.pop_front();
        blockSum = 0; blockCount = 0;

        momentary = juce::jmax (floorDb, lufs (meanOfLast (40)));
        shortTerm = juce::jmax (floorDb, lufs (meanOfLast (300)));

        // 400 ms gating blocks every 100 ms (75 % overlap)
        if (++blocksSinceGate >= 10 && blocks.size() >= 40)
        {
            blocksSinceGate = 0;
            const double e = meanOfLast (40);
            if (lufs (e) > -70.0) gating.push_back (e);
            computeIntegrated();
        }
    }

    void computeIntegrated()
    {
        if (gating.empty()) { integrated = floorDb; return; }
        double s = 0; for (double e : gating) s += e;
        const double relGate = lufs (s / (double) gating.size()) - 10.0;
        double s2 = 0; int n = 0;
        for (double e : gating) if (lufs (e) > relGate) { s2 += e; ++n; }
        integrated = n > 0 ? juce::jmax (floorDb, lufs (s2 / n)) : floorDb;
    }

    void updatePeak (float& current, float linear, float dt)
    {
        const float db = juce::Decibels::gainToDecibels (linear, (float) floorDb);
        current = juce::jmax (db, current - 20.0f * dt);
    }

    void drawBar (juce::Graphics& g, juce::Rectangle<float> r, float db, const juce::String& label)
    {
        auto labelArea = r.removeFromBottom (12.0f);
        g.setColour (theme::background);
        g.fillRect (r);
        const float t = juce::jmap (juce::jlimit ((float) floorDb, 0.0f, db), (float) floorDb, 0.0f, 0.0f, 1.0f);
        g.setColour (theme::levelColour (db));
        g.fillRect (r.withTop (r.getBottom() - r.getHeight() * t));
        g.setColour (theme::grid);
        for (float tick : { -6.f, -12.f, -18.f, -24.f, -36.f, -48.f })
            g.drawHorizontalLine ((int) (r.getBottom() - r.getHeight() * (1.0f - tick / (float) floorDb)), r.getX(), r.getRight());
        g.setColour (theme::textDim);
        g.setFont (theme::font (9.0f));
        g.drawText (label, labelArea, juce::Justification::centred);
    }

    void drawReadout (juce::Graphics& g, juce::Rectangle<float> r, const char* label, double value, const char* unit)
    {
        g.setColour (theme::textDim);
        g.setFont (theme::font (9.0f));
        g.drawText (label, r.removeFromTop (11.0f), juce::Justification::left);
        g.setColour (theme::text);
        g.setFont (theme::font (juce::jmin (20.0f, r.getHeight()), true));
        g.drawText (value <= floorDb + 0.01 ? juce::String ("-inf") : juce::String (value, 1),
                    r, juce::Justification::left);
        g.setColour (theme::textDim);
        g.setFont (theme::font (9.0f));
        g.drawText (unit, r, juce::Justification::right);
    }

    KWeight kL, kR;
    std::deque<double> blocks;        // last 3 s of 10 ms mean-square blocks
    std::vector<double> gating;       // absolute-gated 400 ms block energies
    double blockSum = 0, sampleRate = 48000.0;
    int blockLen = 480, blockCount = 0, blocksSinceGate = 0;

    static constexpr double floorDb = -60.0;
    double momentary = floorDb, shortTerm = floorDb, integrated = floorDb;
    float peakDb[2] { (float) floorDb, (float) floorDb };
    float maxPeakDb = (float) floorDb;
};

} // namespace tera

TERA_REGISTER_METER (tera::Loudness, "loudness", "Loudness", 340, 200)
