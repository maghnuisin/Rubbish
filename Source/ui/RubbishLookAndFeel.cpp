#include "RubbishLookAndFeel.h"
#include "RubbishFonts.h"
#include "RubbishPalette.h"

namespace rubbish
{
    const juce::Identifier RubbishLookAndFeel::sweepColourProperty { "sweepColour" };

    namespace
    {
        bool usesDefaultTypeface (const juce::Font& font)
        {
            return font.getTypefaceName() == juce::Font::getDefaultSansSerifFontName();
        }

        juce::Point<float> pointAt (juce::Point<float> centre, float radius, float angle)
        {
            return centre.getPointOnCircumference (radius, angle);
        }
    }

    RubbishLookAndFeel::RubbishLookAndFeel()
    {
        setPaletteColours();
    }

    void RubbishLookAndFeel::setPaletteColours()
    {
        using namespace palette;
        const std::pair<int, juce::Colour> colours[] {
            { juce::ResizableWindow::backgroundColourId, grime },
            { juce::Label::textColourId, label },
            { juce::Slider::thumbColourId, chalk },
            { juce::Slider::textBoxTextColourId, chalk },
            { juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack },
            { juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack },
            { juce::Slider::textBoxHighlightColourId, hazard.withAlpha (0.4f) },
            { juce::TextEditor::backgroundColourId, screen },
            { juce::TextEditor::textColourId, chalk },
            { juce::TextEditor::highlightColourId, hazard.withAlpha (0.4f) },
            { juce::TextEditor::outlineColourId, knobEdge },
            { juce::TextEditor::focusedOutlineColourId, hazard },
            { juce::CaretComponent::caretColourId, hazard },
            { juce::TextButton::textColourOffId, chalk },
            { juce::TextButton::textColourOnId, chalk },
            { juce::ComboBox::textColourId, chalk },
            { juce::ComboBox::arrowColourId, chalk },
            { juce::PopupMenu::backgroundColourId, panel },
            { juce::PopupMenu::textColourId, chalk },
            { juce::PopupMenu::headerTextColourId, label },
            { juce::PopupMenu::highlightedBackgroundColourId, hazard },
            { juce::PopupMenu::highlightedTextColourId, ink },
            { juce::TooltipWindow::backgroundColourId, tape },
            { juce::TooltipWindow::textColourId, ink },
            { juce::TooltipWindow::outlineColourId, ink.withAlpha (0.4f) },
        };

        for (const auto& [id, colour] : colours)
            setColour (id, colour);
    }

    // ---------------------------------------------------------------- knobs

    void RubbishLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                                               float rotaryStartAngle, float rotaryEndAngle, juce::Slider& slider)
    {
        const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (knobAreaInset);
        const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        const auto grooveWidth = juce::jmax (2.0f, radius * 0.1f);

        drawKnobScale (g, centre, radius);
        drawArc (g, centre, radius * grooveRatio, rotaryStartAngle, rotaryEndAngle, grooveWidth, palette::knobGroove);

        if (const auto& sweep = slider.getProperties()[sweepColourProperty]; ! sweep.isVoid())
            drawArc (g, centre, radius * grooveRatio, 0.5f * (rotaryStartAngle + rotaryEndAngle), angle, grooveWidth,
                     juce::Colour (static_cast<juce::uint32> (static_cast<juce::int64> (sweep))));

        drawKnobBody (g, centre, radius);
        drawPointerAndDot (g, centre, radius, angle, slider.findColour (juce::Slider::thumbColourId));
    }

    // The dotted scale printed round the edge of the knob.
    void RubbishLookAndFeel::drawKnobScale (juce::Graphics& g, juce::Point<float> centre, float radius)
    {
        juce::Path circle;
        circle.addEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre).reduced (1.0f));

        juce::Path dashed;
        const float dashes[] { juce::jmax (1.0f, radius * 0.05f), juce::jmax (2.5f, radius * 0.12f) };
        juce::PathStrokeType (1.5f).createDashedStroke (dashed, circle, dashes, 2);
        g.setColour (palette::knobScale);
        g.fillPath (dashed);
    }

    void RubbishLookAndFeel::drawArc (juce::Graphics& g, juce::Point<float> centre, float radius, float fromAngle,
                                      float toAngle, float thickness, juce::Colour colour)
    {
        if (std::abs (toAngle - fromAngle) < 0.01f)
            return;

        juce::Path arc;
        arc.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, juce::jmin (fromAngle, toAngle),
                           juce::jmax (fromAngle, toAngle), true);
        g.setColour (colour);
        g.strokePath (arc, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Black rubber, with a soft shine up and to the left.
    void RubbishLookAndFeel::drawKnobBody (juce::Graphics& g, juce::Point<float> centre, float radius)
    {
        const auto body = juce::Rectangle<float> (radius * 1.44f, radius * 1.44f).withCentre (centre);
        g.setColour (palette::knobBody);
        g.fillEllipse (body);

        const auto shineCentre = centre.translated (-radius * 0.1f, -radius * 0.14f);
        g.setColour (palette::knobShine);
        g.fillEllipse (juce::Rectangle<float> (radius * 0.84f, radius * 0.84f).withCentre (shineCentre));

        g.setColour (palette::knobEdge);
        g.drawEllipse (body, 1.5f);
    }

    void RubbishLookAndFeel::drawPointerAndDot (juce::Graphics& g, juce::Point<float> centre, float radius, float angle,
                                                juce::Colour colour)
    {
        g.setColour (colour);
        g.drawLine ({ centre, pointAt (centre, radius * 0.56f, angle) }, juce::jmax (2.0f, radius * 0.11f));

        const auto dotRadius = getDotRadius (radius);
        const auto dot = juce::Rectangle<float> (dotRadius * 2.0f, dotRadius * 2.0f)
                             .withCentre (pointAt (centre, radius * grooveRatio, angle));
        g.fillEllipse (dot);
        g.setColour (palette::knobBody);
        g.drawEllipse (dot, 1.2f);
    }

    juce::Label* RubbishLookAndFeel::createSliderTextBox (juce::Slider& slider)
    {
        auto* box = LookAndFeel_V4::createSliderTextBox (slider);
        box->setFont (fonts::mono (11.0f));
        return box;
    }

    // Labels that never chose a font get Space Mono at the size they asked for.
    juce::Font RubbishLookAndFeel::getLabelFont (juce::Label& label)
    {
        const auto font = label.getFont();
        return usesDefaultTypeface (font) ? fonts::mono (font.getHeight(), font.isBold()) : font;
    }

    // ---------------------------------------------------------------- switches

    void RubbishLookAndFeel::drawSwitchFace (juce::Graphics& g, juce::Rectangle<float> bounds, bool isHighlighted,
                                             bool isDown, juce::Colour outline)
    {
        auto face = palette::switchFace;
        if (isHighlighted) face = face.brighter (0.35f);
        if (isDown)        face = palette::knobBody;

        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (bounds.translated (0.0f, 1.5f), 3.0f);
        g.setColour (face);
        g.fillRoundedRectangle (bounds, 3.0f);
        g.setColour (outline);
        g.drawRoundedRectangle (bounds.reduced (0.5f), 3.0f, 1.0f);
    }

    void RubbishLookAndFeel::drawLed (juce::Graphics& g, juce::Point<float> centre, bool isOn)
    {
        const auto led = juce::Rectangle<float> (7.0f, 7.0f).withCentre (centre);

        if (isOn)
        {
            g.setColour (palette::hazard.withAlpha (0.35f));
            g.fillEllipse (led.expanded (3.0f));
        }

        g.setColour (isOn ? palette::hazard : palette::ledOff);
        g.fillEllipse (led);
    }

    void RubbishLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                                   bool isHighlighted, bool isDown)
    {
        const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f, 1.0f).withTrimmedBottom (1.0f);
        drawSwitchFace (g, bounds, isHighlighted, isDown, palette::knobEdge);

        if (button.getClickingTogglesState())
            drawLed (g, { bounds.getX() + 11.0f, bounds.getCentreY() }, button.getToggleState());
    }

    void RubbishLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool)
    {
        auto area = button.getLocalBounds().withTrimmedBottom (2);
        if (button.getClickingTogglesState())
            area.removeFromLeft (ledSpace);

        g.setFont (getTextButtonFont (button, button.getHeight()));
        g.setColour (palette::chalk.withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.4f));
        g.drawFittedText (button.getButtonText().toUpperCase(), area.reduced (4, 0), juce::Justification::centred, 1, 0.7f);
    }

    juce::Font RubbishLookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
    {
        return fonts::mono (juce::jmin (12.0f, static_cast<float> (buttonHeight) * 0.46f), true);
    }

    // ---------------------------------------------------------------- menus

    void RubbishLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool isDown, int, int, int, int,
                                           juce::ComboBox& box)
    {
        auto bounds = juce::Rectangle<int> (width, height).toFloat().reduced (0.5f, 1.0f).withTrimmedBottom (1.0f);
        drawSwitchFace (g, bounds, box.isMouseOver (true), isDown, palette::knobEdge);

        const auto arrow = bounds.removeFromRight (18.0f).withSizeKeepingCentre (7.0f, 4.0f);
        juce::Path triangle;
        triangle.addTriangle (arrow.getTopLeft(), arrow.getTopRight(), arrow.getBottomLeft().withX (arrow.getCentreX()));
        g.setColour (palette::chalk);
        g.fillPath (triangle);
    }

    juce::Font RubbishLookAndFeel::getComboBoxFont (juce::ComboBox& box)
    {
        return fonts::mono (juce::jmin (12.0f, static_cast<float> (box.getHeight()) * 0.5f), true);
    }

    void RubbishLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
    {
        label.setBounds (4, 0, box.getWidth() - 22, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
        label.setMinimumHorizontalScale (0.7f);
    }

    juce::Font RubbishLookAndFeel::getPopupMenuFont()
    {
        return fonts::mono (14.0f);
    }

    void RubbishLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
    {
        g.fillAll (palette::panel);
        g.setColour (palette::knobEdge);
        g.drawRect (0, 0, width, height, 1);
    }
}
