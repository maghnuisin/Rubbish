#pragma once

#include "RubbishLookAndFeel.h"

namespace rubbish
{
    /** The Rubbish knob for knobs an LFO can move. The knob shrinks just enough to
        make room for the LFO rings it actually has (ringCountProperty, set by LfoRings),
        so knobs without LFOs stay big. A knob with volumeWedgeProperty set (Drive)
        also gets a volume-style wedge round the outside: thin at the bottom of its
        travel, widening to the top. */
    class RingedKnobLookAndFeel final : public RubbishLookAndFeel
    {
    public:
        // Ring geometry, shared with LfoRings.
        static constexpr float ringWidth = 2.5f;
        static constexpr float ringGap = 0.5f;
        static constexpr float firstRingGap = 0.5f;
        static constexpr int maxRings = 4;

        static const juce::Identifier volumeWedgeProperty;
        static const juce::Identifier ringCountProperty; // int: how many rings the knob shows

        static bool hasVolumeWedge (const juce::Slider& slider);

        /** Room the given number of rings takes outside the knob. */
        static float getRingsDepth (int ringCount) noexcept;

        /** How far inside the slider's knob area the rings' outer edge may reach. */
        static float getRingsOuterInset (const juce::Slider& slider);

        /** How far inside the slider's knob area the knob itself is drawn. */
        static float getKnobInset (const juce::Slider& slider);

        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                               float rotaryStartAngle, float rotaryEndAngle, juce::Slider& slider) override;

    private:
        static void drawVolumeWedge (juce::Graphics& g, juce::Rectangle<float> wedgeArea, float rotaryStartAngle,
                                     float rotaryEndAngle);

        static constexpr float wedgeThinnest = 0.8f;
        static constexpr float wedgeWidest = 8.0f;
        static constexpr float wedgeGap = 2.0f; // between the wedge and the outermost ring
    };
}
