#include "LfoDisplay.h"
#include "PanelStyle.h"
#include "RubbishFonts.h"
#include "RubbishPalette.h"
#include "LfoColours.h"
#include "LfoShapeEdits.h"
#include "Parameters.h"

#include <cmath>

namespace rubbish
{
    namespace
    {
        juce::RangedAudioParameter& findParameter (juce::AudioProcessorValueTreeState& state, const juce::String& id)
        {
            auto* parameter = state.getParameter (id);
            jassert (parameter != nullptr); // a parameter ID is missing from createParameterLayout()
            return *parameter;
        }

        int readChoice (const juce::RangedAudioParameter& parameter)
        {
            return juce::roundToInt (parameter.convertFrom0to1 (parameter.getValue()));
        }

        // Length (Sync on) choices in quarter notes, assuming 4/4; same order as twistSyncSpeedNames.
        constexpr double lengthsInBeats[] { 1.0 / 6.0, 0.25, 0.375, 1.0 / 3.0, 0.5, 0.75,
                                            2.0 / 3.0, 1.0, 1.5, 4.0 / 3.0, 2.0, 3.0,
                                            4.0, 8.0, 16.0, 32.0 };
        constexpr double beatsPerBar = 4.0;

        const juce::Colour lineColour = juce::Colours::white.withAlpha (0.07f);
    }

    LfoDisplay::LfoDisplay (juce::AudioProcessorValueTreeState& state, LfoShapeStore& shapes,
                            LfoDisplaySource& positions, int index)
        : store (shapes),
          source (positions),
          lfoIndex (index),
          colour (getLfoColour (index)),
          modeParameter (findParameter (state, getLfoIDs (index).mode)),
          gridParameter (findParameter (state, getLfoIDs (index).grid)),
          syncParameter (findParameter (state, getLfoIDs (index).sync)),
          lengthParameter (findParameter (state, getLfoIDs (index).speedSync)),
          shape (shapes.getShape (index))
    {
        static_assert (std::size (lengthsInBeats) == 16);
        store.addChangeListener (this);
        startTimerHz (refreshRateHz);
    }

    LfoDisplay::~LfoDisplay()
    {
        store.removeChangeListener (this);
    }

    void LfoDisplay::changeListenerCallback (juce::ChangeBroadcaster*)
    {
        if (dragTarget == DragTarget::none)
            shape = store.getShape (lfoIndex);

        repaint();
    }

    void LfoDisplay::timerCallback()
    {
        randomHistory[static_cast<size_t> (randomHistoryStart)] = source.getValue (lfoIndex);
        randomHistoryStart = (randomHistoryStart + 1) % randomHistoryLength;
        repaint();
    }

    // ---- Geometry ----

    juce::Rectangle<float> LfoDisplay::getPlotArea() const
    {
        return getLocalBounds().toFloat().reduced (7.0f, 7.0f);
    }

    juce::Point<float> LfoDisplay::toScreen (float x, float y) const
    {
        const auto area = getPlotArea();
        return { area.getX() + x * area.getWidth(), area.getCentreY() - y * 0.5f * area.getHeight() };
    }

    juce::Point<float> LfoDisplay::toShape (juce::Point<float> screen) const
    {
        const auto area = getPlotArea();
        return { juce::jlimit (0.0f, 1.0f, (screen.x - area.getX()) / area.getWidth()),
                 juce::jlimit (-1.0f, 1.0f, (area.getCentreY() - screen.y) * 2.0f / area.getHeight()) };
    }

    float LfoDisplay::getReachX() const { return grabRadiusPixels / juce::jmax (1.0f, getPlotArea().getWidth()); }
    float LfoDisplay::getReachY() const { return 2.0f * grabRadiusPixels / juce::jmax (1.0f, getPlotArea().getHeight()); }

    bool LfoDisplay::isRandomMode() const { return readChoice (modeParameter) == 1; }

    int LfoDisplay::getGridDivisions() const
    {
        return lfoGridDivisions[juce::jlimit (0, lfoGridNames.size() - 1, readChoice (gridParameter))];
    }

    double LfoDisplay::getLengthInBeats() const
    {
        return lengthsInBeats[juce::jlimit (0, 15, readChoice (lengthParameter))];
    }

    // ---- Painting ----

    void LfoDisplay::paint (juce::Graphics& g)
    {
        const auto area = getPlotArea();
        paintBackground (g, area);

        if (isRandomMode())
        {
            paintRandomTrace (g, area);
            return;
        }

        paintGridLines (g, area);
        paintShape (g);
        paintPointsAndHandles (g);
        paintPlayDot (g);
    }

    void LfoDisplay::paintBackground (juce::Graphics& g, juce::Rectangle<float> area) const
    {
        panelStyle::drawScreen (g, getLocalBounds().toFloat());

        g.setColour (lineColour.withMultipliedAlpha (2.0f));
        g.drawHorizontalLine (juce::roundToInt (area.getCentreY()), area.getX(), area.getRight());

        if (syncParameter.getValue() >= 0.5f)
            paintBeatLines (g, area);
    }

    // A line per beat (or per bar for long lengths), brighter on each bar.
    void LfoDisplay::paintBeatLines (juce::Graphics& g, juce::Rectangle<float> area) const
    {
        const auto beats = getLengthInBeats();

        if (beats < 2.0)
            return;

        const auto step = beats > 16.0 ? beatsPerBar : 1.0;

        for (double beat = step; beat < beats - 1.0e-6; beat += step)
        {
            const auto isBar = std::fmod (beat, beatsPerBar) < 1.0e-6;
            const auto x = area.getX() + static_cast<float> (beat / beats) * area.getWidth();
            g.setColour (lineColour.withMultipliedAlpha (isBar ? 3.0f : 1.2f));
            g.drawVerticalLine (juce::roundToInt (x), area.getY(), area.getBottom());
        }
    }

    void LfoDisplay::paintGridLines (juce::Graphics& g, juce::Rectangle<float> area) const
    {
        const auto divisions = getGridDivisions();
        g.setColour (colour.withAlpha (0.12f));

        for (int i = 1; i < divisions; ++i)
        {
            const auto x = area.getX() + area.getWidth() * static_cast<float> (i) / static_cast<float> (divisions);
            const float dashes[] { 2.0f, 3.0f };
            g.drawDashedLine ({ x, area.getY(), x, area.getBottom() }, dashes, 2, 1.0f);
        }
    }

    void LfoDisplay::paintShape (juce::Graphics& g) const
    {
        constexpr int stepsPerSection = 24;
        juce::Path path;
        const auto start = shape.getPoint (0);
        path.startNewSubPath (toScreen (start.x, start.y));

        for (int section = 0; section + 1 < shape.getNumPoints(); ++section)
        {
            const auto& from = shape.getPoint (section);
            const auto& to = shape.getPoint (section + 1);

            for (int step = 1; step <= stepsPerSection; ++step)
            {
                const auto t = static_cast<float> (step) / stepsPerSection;
                path.lineTo (toScreen (from.x + (to.x - from.x) * t, shape.sectionValueAt (section, t)));
            }
        }

        auto fill = path;
        fill.lineTo (toScreen (1.0f, 0.0f));
        fill.lineTo (toScreen (0.0f, 0.0f));
        fill.closeSubPath();
        g.setColour (colour.withAlpha (0.12f));
        g.fillPath (fill);

        g.setColour (colour);
        g.strokePath (path, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void LfoDisplay::paintPointsAndHandles (juce::Graphics& g) const
    {
        for (int section = 0; section + 1 < shape.getNumPoints(); ++section)
        {
            if (! lfoShapeEdits::hasBendHandle (shape, section))
                continue;

            const auto handle = lfoShapeEdits::getBendHandlePosition (shape, section);
            const auto radius = section == hoverHandle ? handleRadius + 1.5f : handleRadius;
            g.setColour (colour.withAlpha (0.8f));
            g.drawEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (toScreen (handle.x, handle.y)), 1.2f);
        }

        for (int i = 0; i < shape.getNumPoints(); ++i)
        {
            const auto& p = shape.getPoint (i);
            const auto radius = i == hoverPoint ? pointRadius + 1.5f : pointRadius;
            g.setColour (colour);
            g.fillEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (toScreen (p.x, p.y)));
        }
    }

    void LfoDisplay::paintPlayDot (juce::Graphics& g) const
    {
        const auto phase = source.getPhase (lfoIndex);
        const auto position = toScreen (phase, shape.valueAt (phase));
        g.setColour (juce::Colours::white);
        g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre (position));
    }

    // Random mode can't be drawn, so show what the LFO has been doing lately, newest on the right.
    void LfoDisplay::paintRandomTrace (juce::Graphics& g, juce::Rectangle<float> area) const
    {
        juce::Path path;

        for (int i = 0; i < randomHistoryLength; ++i)
        {
            const auto value = randomHistory[static_cast<size_t> ((randomHistoryStart + i) % randomHistoryLength)];
            const auto point = toScreen (static_cast<float> (i) / (randomHistoryLength - 1), value);

            if (i == 0)
                path.startNewSubPath (point);
            else
                path.lineTo (point);
        }

        g.setColour (colour.withAlpha (0.85f));
        g.strokePath (path, juce::PathStrokeType (2.0f));

        g.setColour (juce::Colours::white.withAlpha (0.5f));
        g.setFont (fonts::mono (11.0f));
        g.drawText ("Random", area.reduced (4.0f), juce::Justification::topLeft);
    }

    // ---- Editing ----

    void LfoDisplay::mouseMove (const juce::MouseEvent& event)
    {
        if (isRandomMode())
            return;

        const auto position = toShape (event.position);
        const auto point = lfoShapeEdits::findPoint (shape, position.x, position.y, getReachX(), getReachY());
        const auto handle = point ? std::nullopt
                                  : lfoShapeEdits::findBendHandle (shape, position.x, position.y, getReachX(), getReachY());
        hoverPoint = point.value_or (-1);
        hoverHandle = handle.value_or (-1);
        setMouseCursor (point || handle ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::CrosshairCursor);
        repaint();
    }

    void LfoDisplay::mouseDown (const juce::MouseEvent& event)
    {
        if (isRandomMode() || ! event.mods.isLeftButtonDown())
            return;

        editStarted = false;
        shape = store.getShape (lfoIndex);
        const auto position = toShape (event.position);

        if (const auto point = lfoShapeEdits::findPoint (shape, position.x, position.y, getReachX(), getReachY()))
        {
            startPointDrag (*point);
            return;
        }

        if (const auto handle = lfoShapeEdits::findBendHandle (shape, position.x, position.y, getReachX(), getReachY()))
        {
            dragTarget = DragTarget::bend;
            dragIndex = *handle;
            bendAtDragStart = shape.getPoint (*handle).bend;
            justAddedPoint = -1;
            return;
        }

        const auto x = event.mods.isShiftDown() ? position.x : lfoShapeEdits::snapToGrid (position.x, getGridDivisions());

        if (const auto added = lfoShapeEdits::addPoint (shape, x, position.y))
        {
            commit();
            startPointDrag (*added);
            justAddedPoint = *added;
        }
    }

    void LfoDisplay::startPointDrag (int pointIndex)
    {
        dragTarget = DragTarget::point;
        dragIndex = pointIndex;

        if (pointIndex != justAddedPoint)
            justAddedPoint = -1;
    }

    void LfoDisplay::mouseDrag (const juce::MouseEvent& event)
    {
        if (dragTarget == DragTarget::point)
            dragPoint (toShape (event.position), event.mods.isShiftDown());
        else if (dragTarget == DragTarget::bend)
            dragBend (event);
    }

    void LfoDisplay::dragPoint (juce::Point<float> position, bool ignoreGrid)
    {
        const auto x = ignoreGrid ? position.x : lfoShapeEdits::snapToGrid (position.x, getGridDivisions());
        lfoShapeEdits::movePoint (shape, dragIndex, x, position.y);
        commit();
    }

    // Dragging up bows the section upwards.
    void LfoDisplay::dragBend (const juce::MouseEvent& event)
    {
        const auto change = -static_cast<float> (event.getDistanceFromDragStartY()) / bendPixelsForFullRange;
        lfoShapeEdits::setBend (shape, dragIndex, bendAtDragStart + change);
        commit();
    }

    // Sends the edited shape to the store. The first real change of a click or drag
    // marks an undo step, so a click that changes nothing leaves the history alone.
    void LfoDisplay::commit()
    {
        if (shape.hasSamePointsAs (store.getShape (lfoIndex)))
            return;

        if (! editStarted)
        {
            store.beginEdit (lfoIndex);
            editStarted = true;
        }

        store.setShape (lfoIndex, shape);
        repaint();
    }

    void LfoDisplay::mouseUp (const juce::MouseEvent&)
    {
        dragTarget = DragTarget::none;
        dragIndex = -1;
        shape = store.getShape (lfoIndex);
    }

    void LfoDisplay::mouseDoubleClick (const juce::MouseEvent& event)
    {
        if (isRandomMode())
            return;

        editStarted = false;
        shape = store.getShape (lfoIndex);
        const auto position = toShape (event.position);

        if (const auto point = lfoShapeEdits::findPoint (shape, position.x, position.y, getReachX(), getReachY()))
        {
            if (*point != justAddedPoint)
                lfoShapeEdits::deletePoint (shape, *point);
        }
        else if (const auto handle = lfoShapeEdits::findBendHandle (shape, position.x, position.y, getReachX(), getReachY()))
        {
            lfoShapeEdits::setBend (shape, *handle, 0.0f);
        }

        justAddedPoint = -1;
        commit();
    }
}
