// Spectrogram — scrolling log-frequency FFT image, one column per UI tick.
#include "MeterContract.h"
#include "DspHelpers.h"
#include "Theme.h"

namespace tera
{

class Spectrogram : public Meter
{
public:
    Spectrogram()
    {
        image = juce::Image (juce::Image::RGB, historyColumns, rowsTall, true);
        juce::ColourGradient grad (juce::Colour (0xff07060c), 0, 0, juce::Colour (0xfffff3c4), 1, 0, false);
        grad.addColour (0.30, juce::Colour (0xff3b1466));
        grad.addColour (0.55, juce::Colour (0xffc22a7a));
        grad.addColour (0.80, juce::Colour (0xffff8f3d));
        for (int i = 0; i < 256; ++i)
            lut[(size_t) i] = grad.getColourAtPosition ((double) i / 255.0);
    }

    void prepare (double sr) override { sampleRate = sr; }

    void consume (const AudioView& a) override
    {
        if (a.numSamples == 0) return;
        for (int i = 0; i < a.numSamples; ++i)
            analyser.push (mid (a.left[i], a.right[i]));
        analyser.compute();

        const float binHz = analyser.binHz (sampleRate);
        for (int row = 0; row < rowsTall; ++row)
        {
            // row 0 = top = highest frequency
            const float t0 = 1.0f - ((float) row + 1.0f) / (float) rowsTall;
            const float t1 = 1.0f - (float) row / (float) rowsTall;
            const float f0 = logFreqForX (t0), f1 = logFreqForX (t1);
            const float db = analyser.sampleRange (f0 / binHz, f1 / binHz)
                             + 3.0f * std::log2 (0.5f * (f0 + f1) / 1000.0f);
            const int v = (int) juce::jmap (juce::jlimit (minDb, maxDb, db), minDb, maxDb, 0.0f, 255.0f);
            image.setPixelAt (writeCol, row, lut[(size_t) v]);
        }
        writeCol = (writeCol + 1) % historyColumns;
    }

    void paint (juce::Graphics& g, juce::Rectangle<float> r) override
    {
        // oldest part (writeCol … end) on the left, newest (0 … writeCol) on the right
        const float fracOld = (float) (historyColumns - writeCol) / (float) historyColumns;
        auto left = r.removeFromLeft (r.getWidth() * fracOld);
        g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
        g.drawImage (image, (int) left.getX(), (int) left.getY(), (int) std::ceil (left.getWidth()), (int) left.getHeight(),
                     writeCol, 0, historyColumns - writeCol, rowsTall);
        if (writeCol > 0)
            g.drawImage (image, (int) r.getX(), (int) r.getY(), (int) std::ceil (r.getWidth()), (int) r.getHeight(),
                         0, 0, writeCol, rowsTall);
    }

    void reset() override { image.clear (image.getBounds(), juce::Colours::black); analyser.clear(); }

private:
    static constexpr int historyColumns = 600, rowsTall = 256;
    SpectrumAnalyser analyser { 12 };
    juce::Image image;
    std::array<juce::Colour, 256> lut;
    int writeCol = 0;
    double sampleRate = 48000.0;
    float minDb = -96.0f, maxDb = -6.0f;
};

} // namespace tera

TERA_REGISTER_METER (tera::Spectrogram, "spectrogram", "Spectrogram", 480, 240)
