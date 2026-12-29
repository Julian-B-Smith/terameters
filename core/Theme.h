#pragma once
// One place for the look. Restyle everything from here.

#include <juce_gui_basics/juce_gui_basics.h>

namespace tera::theme
{
inline const juce::Colour background { 0xff0d0e12 };
inline const juce::Colour panel      { 0xff15171d };
inline const juce::Colour grid       { 0x22ffffff };
inline const juce::Colour gridStrong { 0x44ffffff };
inline const juce::Colour text       { 0xffc9ccd6 };
inline const juce::Colour textDim    { 0xff6b7080 };
inline const juce::Colour accent     { 0xff7cf2c8 }; // primary trace
inline const juce::Colour accent2    { 0xffff6fa8 }; // secondary trace
inline const juce::Colour warn       { 0xffffb347 };
inline const juce::Colour hot        { 0xffff4d4d };

inline juce::Font font (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), height,
                                          bold ? juce::Font::bold : juce::Font::plain));
}

// Colour for a level in dBFS: accent → warn → hot.
inline juce::Colour levelColour (float db)
{
    if (db > -1.0f)  return hot;
    if (db > -9.0f)  return warn;
    return accent;
}
} // namespace tera::theme
