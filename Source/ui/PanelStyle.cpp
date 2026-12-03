#include "PanelStyle.h"
#include "RubbishFonts.h"
#include "RubbishPalette.h"

namespace rubbish::panelStyle
{
    namespace
    {
        constexpr float cornerRadius = 4.0f;
        constexpr float titleFontHeight = 18.0f;
        constexpr float titleTilt = -1.5f;

        void drawBrushedLines (juce::Graphics& g, juce::Rectangle<float> area)
        {
            g.setColour (juce::Colours::white.withAlpha (0.018f));
            for (auto x = area.getX() + 1.0f; x < area.getRight(); x += 3.0f)
                g.fillRect (x, area.getY(), 1.0f, area.getHeight());
        }

        // Dirt gathered towards the bottom of the panel.
        void drawGrime (juce::Graphics& g, juce::Rectangle<float> area)
        {
            juce::ColourGradient shade (juce::Colours::white.withAlpha (0.03f), area.getTopLeft(),
                                        juce::Colours::black.withAlpha (0.22f), area.getBottomLeft(), false);
            g.setGradientFill (shade);
            g.fillRoundedRectangle (area, cornerRadius);

            juce::ColourGradient smudge (juce::Colours::black.withAlpha (0.28f), area.getBottomRight().translated (-area.getWidth() * 0.2f, 0.0f),
                                         juce::Colours::transparentBlack, area.getBottomRight().translated (-area.getWidth() * 0.6f, -area.getHeight() * 0.5f), true);
            g.setGradientFill (smudge);
            g.fillRoundedRectangle (area, cornerRadius);
        }

        void drawScrew (juce::Graphics& g, juce::Point<float> centre)
        {
            const auto head = juce::Rectangle<float> (6.0f, 6.0f).withCentre (centre);
            g.setColour (juce::Colours::black);
            g.fillEllipse (head.expanded (1.0f));
            g.setGradientFill ({ juce::Colour (0xff8a867a), head.getTopLeft(), juce::Colour (0xff3a382f), head.getBottomRight(), false });
            g.fillEllipse (head);
            g.setColour (juce::Colours::black.withAlpha (0.7f));
            g.drawLine ({ head.getTopLeft().translated (1.5f, 1.5f), head.getBottomRight().translated (-1.5f, -1.5f) }, 1.0f);
        }

        // Torn ends: the four corners pulled in a little, unevenly.
        juce::Path makeTapeShape (juce::Rectangle<float> area)
        {
            juce::Path tape;
            tape.startNewSubPath (area.getX() + area.getWidth() * 0.02f, area.getY());
            tape.lineTo (area.getRight() - area.getWidth() * 0.02f, area.getY() + area.getHeight() * 0.04f);
            tape.lineTo (area.getRight(), area.getBottom());
            tape.lineTo (area.getX(), area.getBottom() - area.getHeight() * 0.04f);
            tape.closeSubPath();
            return tape;
        }
    }

    void drawPanel (juce::Graphics& g, juce::Rectangle<int> bounds, bool withScrews)
    {
        const auto area = bounds.toFloat().reduced (1.0f).withTrimmedBottom (2.0f);

        g.setColour (juce::Colours::black.withAlpha (0.8f));
        g.fillRoundedRectangle (area.translated (0.0f, 2.0f), cornerRadius);
        g.setColour (palette::panel);
        g.fillRoundedRectangle (area, cornerRadius);

        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (area.toNearestInt());
            drawBrushedLines (g, area);
        }

        drawGrime (g, area);
        g.setColour (palette::panelEdge);
        g.drawRoundedRectangle (area, cornerRadius, 1.0f);

        if (withScrews)
        {
            drawScrew (g, area.getTopLeft().translated (8.0f, 8.0f));
            drawScrew (g, area.getTopRight().translated (-8.0f, 8.0f));
        }
    }

    void drawTape (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& text, float fontHeight,
                   float tiltDegrees)
    {
        juce::Graphics::ScopedSaveState state (g);
        g.addTransform (juce::AffineTransform::rotation (juce::degreesToRadians (tiltDegrees), area.getCentreX(), area.getCentreY()));

        const auto shape = makeTapeShape (area);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillPath (shape, juce::AffineTransform::translation (0.0f, 1.5f));
        juce::ColourGradient paper (palette::tape.darker (0.1f), area.getTopLeft(), palette::tape.darker (0.12f), area.getTopRight(), false);
        paper.addColour (0.2, palette::tape);
        paper.addColour (0.8, palette::tape);
        g.setGradientFill (paper);
        g.fillPath (shape);

        g.setColour (palette::ink);
        g.setFont (fonts::marker (fontHeight));
        g.drawText (text, area.withTrimmedTop (2.0f), juce::Justification::centred, false);
    }

    juce::Rectangle<float> getTitleTapeArea (juce::Rectangle<int> bounds, const juce::String& title)
    {
        const auto textWidth = juce::GlyphArrangement::getStringWidth (fonts::marker (titleFontHeight), title);
        return { static_cast<float> (bounds.getX()) + 20.0f, static_cast<float> (bounds.getY()) + 6.0f,
                 textWidth + 26.0f, static_cast<float> (titleHeight) - 10.0f };
    }

    void drawFrame (juce::Graphics& g, juce::Rectangle<int> bounds, const juce::String& title)
    {
        drawPanel (g, bounds);
        drawTape (g, getTitleTapeArea (bounds, title), title.toUpperCase(), titleFontHeight, titleTilt);
    }

    void drawScreen (juce::Graphics& g, juce::Rectangle<float> area)
    {
        g.setColour (palette::screen);
        g.fillRoundedRectangle (area, 3.0f);

        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (area.toNearestInt());
            g.setColour (juce::Colours::white.withAlpha (0.025f));
            for (auto y = area.getY() + 1.0f; y < area.getBottom(); y += 3.0f)
                g.fillRect (area.getX(), y, area.getWidth(), 1.0f);

            // Darker towards the edges, like old glass.
            juce::ColourGradient vignette (juce::Colours::transparentBlack, area.getCentre(),
                                           juce::Colours::black.withAlpha (0.55f), area.getTopLeft(), true);
            g.setGradientFill (vignette);
            g.fillRect (area);
        }

        g.setColour (palette::screenEdge);
        g.drawRoundedRectangle (area.reduced (0.5f), 3.0f, 1.0f);
    }

    juce::Rectangle<int> getContentArea (juce::Rectangle<int> bounds)
    {
        bounds.removeFromTop (titleHeight);
        return bounds.reduced (padding);
    }
}
