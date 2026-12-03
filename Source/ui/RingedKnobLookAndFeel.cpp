#include "RingedKnobLookAndFeel.h"
#include "RubbishPalette.h"

namespace rubbish
{
    const juce::Identifier RingedKnobLookAndFeel::volumeWedgeProperty { "volumeWedge" };

    namespace
    {
        // Room LfoRings uses for up to four rings outside the knob.
        constexpr float ringsDepth = 16.0f;
        constexpr float wedgeGap = 2.0f;
        constexpr float wedgeThinnest = 0.8f;
        constexpr float wedgeWidest = 10.0f;
    }

    bool RingedKnobLookAndFeel::hasVolumeWedge (const juce::Slider& slider)
    {
        return static_cast<bool> (slider.getProperties()[volumeWedgeProperty]);
    }

    float RingedKnobLookAndFeel::getKnobInset (const juce::Slider& slider)
    {
        return knobAreaInset + static_cast<float> (ringSpace + (hasVolumeWedge (slider) ? wedgeSpace : 0));
    }

    void RingedKnobLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                                                  float rotaryStartAngle, float rotaryEndAngle, juce::Slider& slider)
    {
        const auto extra = static_cast<int> (getKnobInset (slider) - knobAreaInset);
        const auto area = juce::Rectangle<int> (x, y, width, height);

        if (hasVolumeWedge (slider))
            drawVolumeWedge (g, area.toFloat().reduced (getKnobInset (slider)), rotaryStartAngle, rotaryEndAngle);

        const auto knobArea = area.reduced (extra);
        RubbishLookAndFeel::drawRotarySlider (g, knobArea.getX(), knobArea.getY(), knobArea.getWidth(),
                                              knobArea.getHeight(), sliderPos, rotaryStartAngle, rotaryEndAngle, slider);
    }

    // A filled band outside the rings whose width grows steadily round the knob's travel.
    void RingedKnobLookAndFeel::drawVolumeWedge (juce::Graphics& g, juce::Rectangle<float> knobArea,
                                                 float rotaryStartAngle, float rotaryEndAngle)
    {
        const auto centre = knobArea.getCentre();
        const auto inner = juce::jmin (knobArea.getWidth(), knobArea.getHeight()) * 0.5f + ringsDepth + wedgeGap;
        constexpr int steps = 72;

        juce::Path wedge;
        for (int i = 0; i <= steps; ++i)
        {
            const auto t = static_cast<float> (i) / steps;
            const auto angle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            const auto outer = centre.getPointOnCircumference (inner + juce::jmap (t, wedgeThinnest, wedgeWidest), angle);
            i == 0 ? wedge.startNewSubPath (outer) : wedge.lineTo (outer);
        }

        for (int i = steps; i >= 0; --i)
        {
            const auto angle = rotaryStartAngle + static_cast<float> (i) / steps * (rotaryEndAngle - rotaryStartAngle);
            wedge.lineTo (centre.getPointOnCircumference (inner, angle));
        }

        wedge.closeSubPath();
        g.setColour (palette::label.withAlpha (0.6f));
        g.fillPath (wedge);
    }
}
