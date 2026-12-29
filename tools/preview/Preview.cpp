// TerametersPreview — renders every registered meter to PNG from a synthetic test
// signal, no DAW needed. Build with -DTERAMETERS_PREVIEW=ON, then:
//   ./TerametersPreview [outDir] [seconds]
#include "MeterContract.h"
#include "Theme.h"
#include <juce_gui_basics/juce_gui_basics.h>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;

    const juce::File outDir = argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1])
                                       : juce::File::getCurrentWorkingDirectory().getChildFile ("preview");
    const double seconds = argc > 2 ? juce::String (argv[2]).getDoubleValue() : 4.0;
    outDir.createDirectory();

    const double sr = 48000.0;
    const int tick = 800, total = (int) (sr * seconds);

    // Test signal: chord + slow chirp + a little noise, slightly wide in stereo.
    std::vector<float> L ((size_t) total), R ((size_t) total);
    juce::Random rng (1);
    double chirpPhase = 0;
    for (int i = 0; i < total; ++i)
    {
        const double t = i / sr, tau = juce::MathConstants<double>::twoPi;
        const double chord = 0.25 * std::sin (tau * 110 * t) + 0.12 * std::sin (tau * 165 * t) + 0.08 * std::sin (tau * 440 * t);
        chirpPhase += tau * (200.0 * std::pow (40.0, std::fmod (t, 2.0) / 2.0)) / sr;
        const double chirp = 0.08 * std::sin (chirpPhase);
        const double env = 0.6 + 0.4 * std::sin (tau * 0.5 * t);
        const float nL = 0.03f * (rng.nextFloat() * 2 - 1), nR = 0.03f * (rng.nextFloat() * 2 - 1);
        L[(size_t) i] = (float) (env * (chord + chirp)) + nL;
        R[(size_t) i] = (float) (env * (0.9 * chord + std::sin (chirpPhase + 0.6) * 0.08)) + nR;
    }

    for (auto& info : tera::meterRegistry())
    {
        auto meter = info.create();
        meter->prepare (sr);
        for (int pos = 0; pos + tick <= total; pos += tick)
            meter->consume ({ L.data() + pos, R.data() + pos, tick, sr });

        const int w = info.defaultWidth * 2, h = info.defaultHeight * 2;
        juce::Image img (juce::Image::ARGB, w, h, true);
        {
            juce::Graphics g (img);
            g.addTransform (juce::AffineTransform::scale (2.0f));
            g.fillAll (tera::theme::panel);
            auto area = juce::Rectangle<float> (0, 0, (float) info.defaultWidth, (float) info.defaultHeight).reduced (6.0f);
            g.setColour (tera::theme::textDim);
            g.setFont (tera::theme::font (10.0f));
            g.drawText (info.name.toUpperCase(), area.removeFromTop (12.0f), juce::Justification::topLeft, false);
            meter->paint (g, area);
        }

        auto file = outDir.getChildFile (info.id + ".png");
        file.deleteFile();
        juce::FileOutputStream os (file);
        juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("wrote %s\n", file.getFullPathName().toRawUTF8());
    }
    return 0;
}
