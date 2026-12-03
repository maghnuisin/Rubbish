#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace rubbish::panelStyle
{
    inline constexpr int titleHeight = 34;
    inline constexpr int padding = 10;

    /** A worn metal panel with its name on a strip of masking tape, top left. */
    void drawFrame (juce::Graphics& g, juce::Rectangle<int> bounds, const juce::String& title);

    /** The metal panel alone; screws in the top corners unless asked not to. */
    void drawPanel (juce::Graphics& g, juce::Rectangle<int> bounds, bool withScrews = true);

    /** A strip of masking tape with marker writing, tilted slightly by tiltDegrees. */
    void drawTape (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& text, float fontHeight,
                   float tiltDegrees);

    /** Where drawFrame puts the title tape, so a panel can place things beside it. */
    juce::Rectangle<float> getTitleTapeArea (juce::Rectangle<int> bounds, const juce::String& title);

    /** Dark display glass with faint scan lines (the Twist and LFO displays). */
    void drawScreen (juce::Graphics& g, juce::Rectangle<float> area);

    /** The area inside a panel's frame, below its title. */
    juce::Rectangle<int> getContentArea (juce::Rectangle<int> bounds);
}
