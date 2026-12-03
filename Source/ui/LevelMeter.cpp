#include "LevelMeter.h"
#include "RubbishFonts.h"
#include "RubbishPalette.h"

namespace rubbish
{
    LevelMeter::LevelMeter (LevelMeterSource& levelSource, const juce::String& captionText)
        : source (levelSource),
          caption (captionText)
    {
        startTimerHz (refreshRateHz);
    }

    void LevelMeter::timerCallback()
    {
        const auto previousBar = barDb;
        const auto previousReadout = formatReadout();

        const auto peakDb = juce::Decibels::gainToDecibels (source.takePeak(), floorDb);
        updateBar (peakDb);
        updateReadout (peakDb);

        if (! juce::approximatelyEqual (barDb, previousBar) || formatReadout() != previousReadout)
            repaint();
    }

    // The bar jumps up immediately to show peaks, then falls slowly so it's readable.
    void LevelMeter::updateBar (float peakDb) noexcept
    {
        barDb = juce::jmax (peakDb, juce::jmax (floorDb, barDb - fallDbPerRefresh));
    }

    // The number holds the highest recent peak long enough to read, then follows the bar.
    void LevelMeter::updateReadout (float peakDb) noexcept
    {
        if (peakDb >= readoutDb)
        {
            readoutDb = peakDb;
            readoutHoldRemaining = readoutHoldRefreshes;
        }
        else if (readoutHoldRemaining > 0)
        {
            --readoutHoldRemaining;
        }
        else
        {
            readoutDb = barDb;
        }
    }

    juce::String LevelMeter::formatReadout() const
    {
        if (readoutDb <= floorDb)
            return "-inf dB";

        return juce::String (readoutDb, 1) + " dB";
    }

    float LevelMeter::levelToProportion (float decibels) const noexcept
    {
        return juce::jlimit (0.0f, 1.0f, (decibels - floorDb) / -floorDb);
    }

    void LevelMeter::paint (juce::Graphics& g)
    {
        auto area = getLocalBounds();
        paintText (g, area.removeFromTop (textHeight), formatReadout());
        paintText (g, area.removeFromBottom (textHeight), caption);

        const auto barArea = area.reduced (0, 4).withSizeKeepingCentre (barWidth, area.getHeight() - 8);
        paintBar (g, barArea.toFloat());
    }

    void LevelMeter::paintText (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& text) const
    {
        g.setColour (palette::label);
        g.setFont (fonts::mono (10.0f));
        g.drawText (text, area, juce::Justification::centred, false);
    }

    // Segmented, green at the bottom through yellow to orange at the top, like an old LED meter.
    void LevelMeter::paintBar (juce::Graphics& g, juce::Rectangle<float> area) const
    {
        g.setColour (palette::screen);
        g.fillRoundedRectangle (area, 2.0f);
        g.setColour (palette::screenEdge);
        g.drawRoundedRectangle (area, 2.0f, 1.0f);

        const auto inside = area.reduced (2.0f);
        const auto filled = inside.withTop (inside.getBottom() - inside.getHeight() * levelToProportion (barDb));

        juce::ColourGradient heat (juce::Colour (0xff5f8f3a), inside.getBottomLeft(), juce::Colour (0xffd85a30), inside.getTopLeft(), false);
        heat.addColour (0.55, juce::Colour (0xff9bbd3c));
        heat.addColour (0.8, palette::hazard);
        g.setGradientFill (heat);
        g.fillRect (filled);

        g.setColour (palette::screen);
        for (auto y = inside.getBottom() - segmentPitch; y > filled.getY(); y -= segmentPitch)
            g.fillRect (inside.getX(), y, inside.getWidth(), 1.5f);
    }
}
