#include "WindowDressing.h"
#include "PanelStyle.h"
#include "RubbishFonts.h"
#include "RubbishPalette.h"

namespace rubbish::windowDressing
{
    namespace
    {
        constexpr int speckCount = 180;
        constexpr float logoHeight = 26.0f;
        constexpr juce::int64 speckSeed = 1977; // fixed, so the dirt never moves between repaints

        void drawStains (juce::Graphics& g, juce::Rectangle<float> area)
        {
            const std::pair<juce::Point<float>, juce::Colour> stains[] {
                { { area.getWidth() * 0.12f, area.getHeight() * 0.88f }, juce::Colour (0x38a07a30) },
                { { area.getWidth() * 0.82f, area.getHeight() * 0.18f }, juce::Colour (0x28506a30) },
            };

            for (const auto& [centre, colour] : stains)
            {
                g.setGradientFill ({ colour, centre, colour.withAlpha (0.0f), centre.translated (area.getWidth() * 0.3f, 0.0f), true });
                g.fillRect (area);
            }
        }

        void drawVignette (juce::Graphics& g, juce::Rectangle<float> area)
        {
            g.setGradientFill ({ juce::Colours::transparentBlack, area.getCentre(),
                                 juce::Colours::black.withAlpha (0.55f), area.getTopLeft(), true });
            g.fillRect (area);
        }

        void drawSpecks (juce::Graphics& g, juce::Rectangle<float> area)
        {
            juce::Random random (speckSeed);

            for (int i = 0; i < speckCount; ++i)
            {
                const auto x = area.getX() + random.nextFloat() * area.getWidth();
                const auto y = area.getY() + random.nextFloat() * area.getHeight();
                const auto size = 0.6f + random.nextFloat() * 1.6f;
                g.setColour ((random.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.05f + random.nextFloat() * 0.08f));
                g.fillEllipse (x, y, size, size);
            }
        }

        void drawStripe (juce::Graphics& g, juce::Rectangle<float> area)
        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (area.toNearestInt());
            g.fillAll (palette::grime);
            g.setColour (palette::hazard.withAlpha (0.85f));

            constexpr float band = 9.0f;
            for (auto x = area.getX() - area.getHeight(); x < area.getRight(); x += band * 2.0f)
            {
                juce::Path slant;
                slant.addQuadrilateral (x, area.getBottom(), x + band, area.getBottom(),
                                        x + band + area.getHeight(), area.getY(), x + area.getHeight(), area.getY());
                g.fillPath (slant);
            }
        }

        void drawLogo (juce::Graphics& g, juce::Rectangle<float> area)
        {
            const auto font = fonts::logo (logoHeight);
            const auto width = juce::GlyphArrangement::getStringWidth (font, "RUBBISH") + 8.0f;
            const auto logoArea = area.withWidth (width);

            juce::Graphics::ScopedSaveState state (g);
            g.addTransform (juce::AffineTransform::rotation (juce::degreesToRadians (-1.0f), logoArea.getCentreX(), logoArea.getCentreY()));
            g.setFont (font);
            g.setColour (juce::Colours::black);
            g.drawText ("RUBBISH", logoArea.translated (2.0f, 2.0f), juce::Justification::centredLeft, false);
            g.setColour (palette::chalk);
            g.drawText ("RUBBISH", logoArea, juce::Justification::centredLeft, false);
        }
    }

    void drawBackground (juce::Graphics& g, juce::Rectangle<int> bounds)
    {
        const auto area = bounds.toFloat();
        g.fillAll (palette::grime);
        drawStains (g, area);
        drawSpecks (g, area);
        drawVignette (g, area);
    }

    void drawHeader (juce::Graphics& g, juce::Rectangle<int> area)
    {
        auto header = area.toFloat();
        drawStripe (g, header.removeFromBottom (static_cast<float> (stripeHeight)));
        header.reduce (12.0f, 0.0f);

        drawLogo (g, header);

        const auto logoWidth = juce::GlyphArrangement::getStringWidth (fonts::logo (logoHeight), "RUBBISH") + 16.0f;
        panelStyle::drawTape (g, { header.getX() + logoWidth, header.getCentreY() - 8.5f, 92.0f, 17.0f },
                              "by Idiot Audio", 11.0f, 2.0f);

        g.setColour (palette::dim);
        g.setFont (fonts::mono (9.0f));
        g.drawText ("STEREO DISTORTION", header, juce::Justification::centredRight, false);
    }
}
