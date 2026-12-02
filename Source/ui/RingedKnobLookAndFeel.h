#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace rubbish
{
    /** The standard knob, drawn a little smaller so the LFO rings around it have
        room to be thick and easy to grab. Used only by knobs an LFO can move. */
    class RingedKnobLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        /** Extra space on every side, on top of the 10 px LookAndFeel_V4 already leaves. */
        static constexpr int ringSpace = 6;

        /** LookAndFeel_V4 draws a knob 10 px inside the area it is given. */
        static constexpr float totalKnobInset = 10.0f + static_cast<float> (ringSpace);

        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                               float rotaryStartAngle, float rotaryEndAngle, juce::Slider& slider) override
        {
            LookAndFeel_V4::drawRotarySlider (g, x + ringSpace, y + ringSpace,
                                              juce::jmax (0, width - 2 * ringSpace), juce::jmax (0, height - 2 * ringSpace),
                                              sliderPos, rotaryStartAngle, rotaryEndAngle, slider);
        }
    };
}
