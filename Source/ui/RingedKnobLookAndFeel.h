#pragma once

#include "RubbishLookAndFeel.h"

namespace rubbish
{
    /** The Rubbish knob, drawn smaller so the LFO rings around it have room to be
        thick and easy to grab. Used only by knobs an LFO can move. A knob with
        volumeWedgeProperty set (Drive) also gets a volume-style wedge around the
        rings: thin at the bottom of its travel, widening to the top. */
    class RingedKnobLookAndFeel final : public RubbishLookAndFeel
    {
    public:
        /** Extra space on every side for the rings, on top of RubbishLookAndFeel's own inset. */
        static constexpr int ringSpace = 6;

        /** Further space outside the rings for the wedge. */
        static constexpr int wedgeSpace = 13;

        static const juce::Identifier volumeWedgeProperty;

        static bool hasVolumeWedge (const juce::Slider& slider);

        /** How far inside the slider's knob area the knob itself is drawn. */
        static float getKnobInset (const juce::Slider& slider);

        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                               float rotaryStartAngle, float rotaryEndAngle, juce::Slider& slider) override;

    private:
        static void drawVolumeWedge (juce::Graphics& g, juce::Rectangle<float> knobArea, float rotaryStartAngle,
                                     float rotaryEndAngle);
    };
}
