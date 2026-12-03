#pragma once

#include <juce_graphics/juce_graphics.h>

/** The three bundled fonts (Resources/fonts; licences alongside them). */
namespace rubbish::fonts
{
    /** Rubik Dirt: the RUBBISH logo only. */
    juce::Font logo (float height);

    /** Permanent Marker: tape labels, notch and LFO names. */
    juce::Font marker (float height);

    /** Space Mono: values and small labels; also the window's default font. */
    juce::Font mono (float height, bool bold = false);
    juce::Typeface::Ptr monoTypeface (bool bold);
}
