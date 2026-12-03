#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace rubbish
{
    /** The grimy / trashy Idiot Audio look (prd.md "Look"): black rubber knobs with a
        pointer and dot, stomp-button switches with a yellow LED, matching menus, and
        Space Mono for every label that doesn't ask for another font. */
    class RubbishLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        RubbishLookAndFeel();

        /** Knob geometry, shared with LfoRings so its handle sits exactly on the drawn dot.
            A knob is drawn this far inside the area it is given (kept small so knobs are big). */
        static constexpr float knobAreaInset = 3.0f;
        static constexpr float grooveRatio = 0.86f; // the dot and groove, as a fraction of the knob's radius
        static float getDotRadius (float knobRadius) noexcept { return juce::jmax (2.5f, knobRadius * 0.12f); }

        /** Set on a knob (ARGB as int64) to draw its sweep from the centre in that colour (Move). */
        static const juce::Identifier sweepColourProperty;

        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                               float rotaryStartAngle, float rotaryEndAngle, juce::Slider& slider) override;
        juce::Label* createSliderTextBox (juce::Slider& slider) override;
        juce::Font getLabelFont (juce::Label& label) override;

        void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                                   bool isHighlighted, bool isDown) override;
        void drawButtonText (juce::Graphics& g, juce::TextButton& button, bool isHighlighted, bool isDown) override;
        juce::Font getTextButtonFont (juce::TextButton& button, int buttonHeight) override;

        void drawComboBox (juce::Graphics& g, int width, int height, bool isDown, int buttonX, int buttonY,
                           int buttonW, int buttonH, juce::ComboBox& box) override;
        juce::Font getComboBoxFont (juce::ComboBox& box) override;
        void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override;

        juce::Font getPopupMenuFont() override;
        void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override;

        /** A switch's face: dark, slightly raised, outlined. Also used by custom buttons. */
        static void drawSwitchFace (juce::Graphics& g, juce::Rectangle<float> bounds, bool isHighlighted, bool isDown,
                                    juce::Colour outline);

        static void drawLed (juce::Graphics& g, juce::Point<float> centre, bool isOn);

    private:
        void setPaletteColours();

        static void drawKnobScale (juce::Graphics& g, juce::Point<float> centre, float radius);
        static void drawArc (juce::Graphics& g, juce::Point<float> centre, float radius, float fromAngle,
                             float toAngle, float thickness, juce::Colour colour);
        static void drawKnobBody (juce::Graphics& g, juce::Point<float> centre, float radius);
        static void drawPointerAndDot (juce::Graphics& g, juce::Point<float> centre, float radius, float angle,
                                       juce::Colour colour);

        static constexpr int ledSpace = 18;
    };
}
