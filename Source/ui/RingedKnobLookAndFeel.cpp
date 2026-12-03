#include "RingedKnobLookAndFeel.h"

#include <cmath>
#include "RubbishPalette.h"

namespace rubbish
{
    const juce::Identifier RingedKnobLookAndFeel::volumeWedgeProperty { "volumeWedge" };
    const juce::Identifier RingedKnobLookAndFeel::ringCountProperty { "lfoRingCount" };

    bool RingedKnobLookAndFeel::hasVolumeWedge (const juce::Slider& slider)
    {
        return static_cast<bool> (slider.getProperties()[volumeWedgeProperty]);
    }

    float RingedKnobLookAndFeel::getRingsDepth (int ringCount) noexcept
    {
        const auto count = juce::jlimit (0, maxRings, ringCount);
        return count == 0 ? 0.0f : firstRingGap + static_cast<float> (count) * (ringWidth + ringGap);
    }

    float RingedKnobLookAndFeel::getRingsOuterInset (const juce::Slider& slider)
    {
        return knobAreaInset + (hasVolumeWedge (slider) ? wedgeWidest + wedgeGap : 0.0f);
    }

    float RingedKnobLookAndFeel::getKnobInset (const juce::Slider& slider)
    {
        const auto ringCount = static_cast<int> (slider.getProperties()[ringCountProperty]);
        // Whole pixels, so the knob drawn here and LfoRings' handle line up exactly.
        return knobAreaInset + std::round (getRingsOuterInset (slider) - knobAreaInset + getRingsDepth (ringCount));
    }

    void RingedKnobLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                                                  float rotaryStartAngle, float rotaryEndAngle, juce::Slider& slider)
    {
        const auto area = juce::Rectangle<int> (x, y, width, height).toFloat();

        if (hasVolumeWedge (slider))
            drawVolumeWedge (g, area.reduced (knobAreaInset), rotaryStartAngle, rotaryEndAngle);

        // RubbishLookAndFeel adds its own knobAreaInset, so pass it only the extra.
        const auto knobArea = juce::Rectangle<int> (x, y, width, height).reduced (juce::roundToInt (getKnobInset (slider) - knobAreaInset));
        RubbishLookAndFeel::drawRotarySlider (g, knobArea.getX(), knobArea.getY(), knobArea.getWidth(), knobArea.getHeight(),
                                              sliderPos, rotaryStartAngle, rotaryEndAngle, slider);
    }

    // A filled band round the outside whose width grows steadily round the knob's travel.
    void RingedKnobLookAndFeel::drawVolumeWedge (juce::Graphics& g, juce::Rectangle<float> wedgeArea,
                                                 float rotaryStartAngle, float rotaryEndAngle)
    {
        const auto centre = wedgeArea.getCentre();
        const auto inner = juce::jmin (wedgeArea.getWidth(), wedgeArea.getHeight()) * 0.5f - wedgeWidest;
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
