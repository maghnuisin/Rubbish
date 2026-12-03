#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/** The window's own artwork, behind and above the panels (prd.md "Look"). */
namespace rubbish::windowDressing
{
    inline constexpr int headerHeight = 34;
    inline constexpr int stripeHeight = 4;

    /** Dirty charcoal, darker at the edges, with faint scratches and specks. */
    void drawBackground (juce::Graphics& g, juce::Rectangle<int> bounds);

    /** RUBBISH logo, "by Idiot Audio" tape sticker, and the hazard stripe under them. */
    void drawHeader (juce::Graphics& g, juce::Rectangle<int> area);
}
