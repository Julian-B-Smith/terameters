#pragma once
// Small reusable pieces for meter authors. Use them or don't.

#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <vector>

namespace tera
{

inline float mid  (float l, float r) noexcept { return 0.5f * (l + r); }
inline float side (float l, float r) noexcept { return 0.5f * (l - r); }

// Mono ring buffer with "give me the latest N samples, oldest first".
class HistoryBuffer
{
public:
    explicit HistoryBuffer (int size = 16384) : data ((size_t) size, 0.0f) {}

    void push (float x) noexcept
    {
        data[(size_t) write] = x;
        write = (write + 1) % (int) data.size();
    }

    void copyLatest (std::vector<float>& dest, int n) const
    {
        n = juce::jmin (n, (int) data.size());
        dest.resize ((size_t) n);
        int start = write - n;
        if (start < 0) start += (int) data.size();
        for (int i = 0; i < n; ++i)
            dest[(size_t) i] = data[(size_t) ((start + i) % (int) data.size())];
    }

    void clear() { std::fill (data.begin(), data.end(), 0.0f); }
    int size() const noexcept { return (int) data.size(); }

private:
    std::vector<float> data;
    int write = 0;
};

// FFT magnitude analyser over the most recent 2^order samples.
class SpectrumAnalyser
{
public:
    explicit SpectrumAnalyser (int order = 12)
        : fftSize (1 << order), fft (order),
          window ((size_t) fftSize, juce::dsp::WindowingFunction<float>::hann, false),
          history (fftSize * 2), frame ((size_t) fftSize * 2, 0.0f), magnitudesDb ((size_t) fftSize / 2, -120.0f)
    {}

    void push (float x) noexcept { history.push (x); }

    // Computes magnitudes (dBFS-ish, normalised so a full-scale sine ≈ 0 dB).
    const std::vector<float>& compute()
    {
        history.copyLatest (scratch, fftSize);
        std::fill (frame.begin(), frame.end(), 0.0f);
        std::copy (scratch.begin(), scratch.end(), frame.begin());
        window.multiplyWithWindowingTable (frame.data(), (size_t) fftSize);
        fft.performFrequencyOnlyForwardTransform (frame.data(), true);

        const float norm = 4.0f / (float) fftSize; // hann coherent gain 0.5, one-sided ×2
        for (int i = 0; i < fftSize / 2; ++i)
            magnitudesDb[(size_t) i] = juce::Decibels::gainToDecibels (frame[(size_t) i] * norm, -140.0f);
        return magnitudesDb;
    }

    // Sample the last computed spectrum at a fractional bin range [b0, b1]:
    // interpolates when the range is narrower than a bin, takes the max otherwise.
    float sampleRange (float b0, float b1) const noexcept
    {
        const int last = fftSize / 2 - 1;
        if (b1 - b0 < 1.0f)
        {
            const float c  = juce::jlimit (0.0f, (float) last, 0.5f * (b0 + b1));
            const int   i  = (int) c;
            const int   j  = juce::jmin (i + 1, last);
            const float t  = c - (float) i;
            return magnitudesDb[(size_t) i] * (1.0f - t) + magnitudesDb[(size_t) j] * t;
        }
        float best = -140.0f;
        for (int i = juce::jmax (0, (int) std::ceil (b0)); i <= juce::jmin (last, (int) b1); ++i)
            best = juce::jmax (best, magnitudesDb[(size_t) i]);
        return best;
    }

    int getSize() const noexcept { return fftSize; }
    float binHz (double sampleRate) const noexcept { return (float) (sampleRate / fftSize); }
    void clear() { history.clear(); }

private:
    int fftSize;
    juce::dsp::FFT fft;
    juce::dsp::WindowingFunction<float> window;
    HistoryBuffer history;
    std::vector<float> scratch, frame, magnitudesDb;
};

// Log-frequency axis helpers (20 Hz – 20 kHz).
inline float logFreqForX (float x01, float lo = 20.0f, float hi = 20000.0f) noexcept
{
    return lo * std::pow (hi / lo, x01);
}
inline float xForLogFreq (float hz, float lo = 20.0f, float hi = 20000.0f) noexcept
{
    return std::log (hz / lo) / std::log (hi / lo);
}

} // namespace tera
