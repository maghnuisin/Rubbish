#include "LfoRings.h"
#include "RubbishFonts.h"
#include "RubbishPalette.h"
#include "LfoColours.h"
#include "Parameters.h"
#include "RingedKnobLookAndFeel.h"
#include "RubbishPalette.h"

#include <cmath>

namespace rubbish
{
    namespace
    {
        juce::RangedAudioParameter* findParameter (juce::AudioProcessorValueTreeState& state, const juce::String& id)
        {
            auto* parameter = state.getParameter (id);
            jassert (parameter != nullptr); // a parameter ID is missing from createParameterLayout()
            return parameter;
        }

        float readValue (const juce::RangedAudioParameter& parameter)
        {
            return parameter.convertFrom0to1 (parameter.getValue());
        }
    }

    LfoRings::LfoRings (juce::AudioProcessorValueTreeState& state, LfoConnectionStore& connectionStore,
                        juce::Slider& sliderToRing, int target)
        : connections (connectionStore), knob (sliderToRing), targetIndex (target)
    {
        for (int lfo = 0; lfo < numLfos; ++lfo)
            rings[static_cast<size_t> (lfo)] = { findParameter (state, getModAmountID (lfo, target)),
                                                 findParameter (state, getLfoIDs (lfo).unipolar) };

        setInterceptsMouseClicks (true, false);
        publishRingCount();
        colourKnobPointer();
        startTimerHz (15);
    }

    // Repaint only when something a ring shows has changed.
    void LfoRings::timerCallback()
    {
        if (const auto now = fingerprint(); now != lastFingerprint)
        {
            lastFingerprint = now;
            publishRingCount();
            colourKnobPointer();
            repaint();
        }
    }

    // The knob's pointer and dot take the colour of its one LFO (grey when bypassed),
    // so the dot reads as that LFO's handle. With none, or several, they stay chalk white.
    void LfoRings::colourKnobPointer()
    {
        const auto colour = countVisible() == 1 ? getRingColour (findOnlyVisible()) : palette::chalk;

        if (colour != knob.findColour (juce::Slider::thumbColourId))
            knob.setColour (juce::Slider::thumbColourId, colour);
    }

    // The knob shrinks to make room for exactly the rings it shows.
    void LfoRings::publishRingCount()
    {
        auto& properties = knob.getProperties();
        const auto count = countVisible();

        if (static_cast<int> (properties[RingedKnobLookAndFeel::ringCountProperty]) != count)
        {
            properties.set (RingedKnobLookAndFeel::ringCountProperty, count);
            knob.repaint();
        }
    }

    juce::uint64 LfoRings::fingerprint() const
    {
        auto hash = static_cast<juce::uint64> (juce::roundToInt (knob.valueToProportionOfLength (knob.getValue()) * 10000.0));

        for (int lfo = 0; lfo < numLfos; ++lfo)
        {
            hash = hash * 1000003u + static_cast<juce::uint64> (juce::roundToInt (getAmount (lfo) * 1000.0f) + 2000);
            hash = hash * 31u + (isVisible (lfo) ? 1u : 0u) + (readValue (*rings[static_cast<size_t> (lfo)].unipolar) >= 0.5f ? 2u : 0u)
                   + (connections.isBypassed (lfo, targetIndex) ? 4u : 0u);
        }

        return hash;
    }

    float LfoRings::getAmount (int lfoIndex) const
    {
        return readValue (*rings[static_cast<size_t> (lfoIndex)].amount) * 0.01f;
    }

    // A ring shows while the LFO is connected, or whenever its amount isn't 0
    // (e.g. set by automation), so nothing ever moves a knob invisibly.
    bool LfoRings::isVisible (int lfoIndex) const
    {
        return connections.isConnected (lfoIndex, targetIndex) || ! isRingAmountZero (getAmount (lfoIndex) * 100.0f);
    }

    juce::Rectangle<float> LfoRings::getKnobCircle() const
    {
        const auto layout = knob.getLookAndFeel().getSliderLayout (knob);
        const auto area = layout.sliderBounds.toFloat().reduced (RingedKnobLookAndFeel::getKnobInset (knob));
        const auto size = juce::jmin (area.getWidth(), area.getHeight());
        return getLocalArea (&knob, area.withSizeKeepingCentre (size, size));
    }

    // The furthest out a ring can reach (four rings, or Drive's inside its wedge).
    juce::Rectangle<float> LfoRings::getRingsOuterCircle() const
    {
        const auto layout = knob.getLookAndFeel().getSliderLayout (knob);
        const auto area = layout.sliderBounds.toFloat().reduced (RingedKnobLookAndFeel::getRingsOuterInset (knob));
        const auto size = juce::jmin (area.getWidth(), area.getHeight());
        return getLocalArea (&knob, area.withSizeKeepingCentre (size, size));
    }

    float LfoRings::getRingRadius (int ringNumber) const
    {
        return getKnobCircle().getWidth() * 0.5f + firstRingGap + ringWidth * 0.5f
               + static_cast<float> (ringNumber) * (ringWidth + ringGap);
    }

    void LfoRings::paint (juce::Graphics& g)
    {
        if (dropHighlight)
        {
            g.setColour (juce::Colours::white.withAlpha (0.35f));
            g.drawEllipse (getRingsOuterCircle().reduced (0.75f), 1.5f);
        }

        int ringNumber = 0;

        for (int lfo = 0; lfo < numLfos; ++lfo)
            if (isVisible (lfo))
                paintRing (g, lfo, ringNumber++);

        if (countVisible() == 1 && (hoveredLfo >= 0 || draggedLfo >= 0))
            paintDotHighlight (g);

        if (draggedLfo >= 0)
            paintDragReadout (g);
    }

    // A ring in the LFO's colour around the knob's dot shows it can be pulled.
    void LfoRings::paintDotHighlight (juce::Graphics& g) const
    {
        const auto lfo = findOnlyVisible();
        const auto size = 2.0f * (getKnobDotRadius() + 2.0f);
        g.setColour (getRingColour (lfo));
        g.drawEllipse (juce::Rectangle<float> (size, size).withCentre (getKnobDotCentre()), 2.0f);
    }

    float LfoRings::getKnobPosition() const
    {
        return static_cast<float> (knob.valueToProportionOfLength (knob.getValue()));
    }

    float LfoRings::angleForProportion (float proportion) const
    {
        const auto params = knob.getRotaryParameters();
        return params.startAngleRadians
               + (params.endAngleRadians - params.startAngleRadians) * juce::jlimit (0.0f, 1.0f, proportion);
    }

    // Bypassed rings keep their amount but turn grey.
    juce::Colour LfoRings::getRingColour (int lfoIndex) const
    {
        return connections.isBypassed (lfoIndex, targetIndex) ? palette::bypassed : getLfoColour (lfoIndex);
    }

    void LfoRings::paintRing (juce::Graphics& g, int lfoIndex, int ringNumber) const
    {
        const auto position = getKnobPosition();
        const auto amount = getAmount (lfoIndex);
        const auto unipolar = readValue (*rings[static_cast<size_t> (lfoIndex)].unipolar) >= 0.5f;
        const auto centre = getKnobCircle().getCentre();
        const auto radius = getRingRadius (ringNumber);
        const auto colour = getRingColour (lfoIndex);

        auto arc = [&] (float from, float to, float alpha)
        {
            const auto a = angleForProportion (juce::jmin (from, to));
            const auto b = angleForProportion (juce::jmax (from, to));
            juce::Path path;
            path.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, a, b, true);
            g.setColour (colour.withAlpha (alpha));
            g.strokePath (path, juce::PathStrokeType (ringWidth, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
        };

        // Faint track all the way round, so a ring at 0% can still be seen and grabbed.
        arc (0.0f, 1.0f, 0.2f);

        // The whole stretch the LFO sweeps over: one way when Unipolar, both ways otherwise.
        const auto otherEnd = unipolar ? position : position - amount;
        arc (otherEnd, position + amount, 0.9f);

        paintEndDot (g, centre, radius, otherEnd, colour, false);
        paintEndDot (g, centre, radius, position + amount, colour, true);
    }

    void LfoRings::paintEndDot (juce::Graphics& g, juce::Point<float> centre, float radius, float proportion,
                                juce::Colour colour, bool solid) const
    {
        const auto angle = angleForProportion (proportion);
        const auto dot = centre.getPointOnCircumference (radius, angle);
        const auto bounds = juce::Rectangle<float> (endDotRadius * 2.0f, endDotRadius * 2.0f).withCentre (dot);

        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.fillEllipse (bounds.expanded (1.0f));
        g.setColour (colour);

        if (solid)
            g.fillEllipse (bounds);
        else
            g.drawEllipse (bounds.reduced (0.75f), 1.5f);
    }

    void LfoRings::paintDragReadout (juce::Graphics& g) const
    {
        g.setColour (getRingColour (draggedLfo));
        g.setFont (fonts::mono (12.0f, true));
        g.drawText (describe (draggedLfo), getLocalBounds().removeFromTop (14), juce::Justification::centred);
    }

    juce::String LfoRings::describe (int lfoIndex) const
    {
        const auto percent = juce::roundToInt (getAmount (lfoIndex) * 100.0f);
        return "LFO " + juce::String (lfoIndex + 1) + ": " + (percent > 0 ? "+" : "") + juce::String (percent) + "%"
               + (connections.isBypassed (lfoIndex, targetIndex) ? " (bypassed)" : "");
    }

    int LfoRings::countVisible() const
    {
        int count = 0;

        for (int lfo = 0; lfo < numLfos; ++lfo)
            if (isVisible (lfo))
                ++count;

        return count;
    }

    int LfoRings::findOnlyVisible() const
    {
        for (int lfo = 0; lfo < numLfos; ++lfo)
            if (isVisible (lfo))
                return lfo;

        return -1;
    }

    // Where RubbishLookAndFeel draws the knob's own position dot.
    juce::Point<float> LfoRings::getKnobDotCentre() const
    {
        const auto radius = getKnobCircle().getWidth() * 0.5f;
        return getKnobCircle().getCentre().getPointOnCircumference (radius * RubbishLookAndFeel::grooveRatio,
                                                                    angleForProportion (getKnobPosition()));
    }

    float LfoRings::getKnobDotRadius() const
    {
        return RubbishLookAndFeel::getDotRadius (getKnobCircle().getWidth() * 0.5f);
    }

    int LfoRings::findRingAt (juce::Point<float> position) const
    {
        const auto distance = position.getDistanceFrom (getKnobCircle().getCentre());
        int ringNumber = 0;

        for (int lfo = 0; lfo < numLfos; ++lfo)
        {
            if (! isVisible (lfo))
                continue;

            if (std::abs (distance - getRingRadius (ringNumber)) <= 0.5f * (ringWidth + ringGap) + 1.0f)
                return lfo;

            ++ringNumber;
        }

        return -1;
    }

    // With one LFO on the knob, its handle is the knob's own dot and the rest of the
    // knob turns the knob. With two or more, each ring is grabbed directly.
    int LfoRings::findHandleAt (juce::Point<float> position) const
    {
        const auto visible = countVisible();

        if (visible == 1)
            return position.getDistanceFrom (getKnobDotCentre()) <= getKnobDotRadius() + dotGrabMargin
                       ? findOnlyVisible() : -1;

        return visible > 1 ? findRingAt (position) : -1;
    }

    bool LfoRings::hitTest (int x, int y)
    {
        return findHandleAt ({ static_cast<float> (x), static_cast<float> (y) }) >= 0;
    }

    void LfoRings::mouseMove (const juce::MouseEvent& event)
    {
        const auto lfo = findHandleAt (event.position);
        setTooltip (lfo >= 0 ? describe (lfo) + "  (drag up or down to set, right-click for Bypass / Remove)"
                             : juce::String());
        setMouseCursor (lfo >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor);
        setHoveredHandle (lfo);
    }

    void LfoRings::setHoveredHandle (int lfoIndex)
    {
        if (hoveredLfo != lfoIndex)
        {
            hoveredLfo = lfoIndex;
            repaint();
        }
    }

    void LfoRings::mouseExit (const juce::MouseEvent&)
    {
        setMouseCursor (juce::MouseCursor::NormalCursor);
        setHoveredHandle (-1);
    }

    void LfoRings::mouseDown (const juce::MouseEvent& event)
    {
        const auto lfo = findHandleAt (event.position);

        if (lfo < 0)
            return;

        if (event.mods.isPopupMenu())
        {
            showLfoMenu();
            return;
        }

        draggedLfo = lfo;
        dragAmount = getAmount (lfo);
        lastDragY = event.position.y;
        rings[static_cast<size_t> (lfo)].amount->beginChangeGesture();
        repaint(); // shows the amount while dragging
    }

    void LfoRings::mouseDrag (const juce::MouseEvent& event)
    {
        if (draggedLfo < 0)
            return;

        // Up is more, down is less; carrying on down past 0% goes negative, so one
        // straight motion sweeps the whole -100%..+100%. Measured step by step, so
        // pressing Shift mid-drag never makes the amount jump.
        const auto scale = event.mods.isShiftDown() ? fineDragScale : 1.0f;
        dragAmount = juce::jlimit (-1.0f, 1.0f, dragAmount + (lastDragY - event.position.y) * scale / pixelsForFullAmount);
        lastDragY = event.position.y;

        auto& amount = *rings[static_cast<size_t> (draggedLfo)].amount;
        amount.setValueNotifyingHost (amount.convertTo0to1 (dragAmount * 100.0f));
        repaint();
    }

    void LfoRings::mouseUp (const juce::MouseEvent&)
    {
        if (draggedLfo >= 0)
            rings[static_cast<size_t> (draggedLfo)].amount->endChangeGesture();

        draggedLfo = -1;
        repaint();
    }

    void LfoRings::showLfoMenu()
    {
        juce::PopupMenu menu;

        for (int lfo = 0; lfo < numLfos; ++lfo)
            if (isVisible (lfo))
                addLfoToMenu (menu, lfo);

        if (menu.getNumItems() == 0)
            menu.addItem ("No LFOs on this knob: drag an LFO's handle onto it", false, false, [] {});

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this));
    }

    void LfoRings::addLfoToMenu (juce::PopupMenu& menu, int lfoIndex)
    {
        menu.addSectionHeader (describe (lfoIndex));

        juce::PopupMenu::Item bypass ("Bypass LFO " + juce::String (lfoIndex + 1));
        bypass.setTicked (connections.isBypassed (lfoIndex, targetIndex))
              .setAction ([this, lfoIndex] { toggleBypass (lfoIndex); });
        menu.addItem (bypass);

        menu.addItem ("Remove LFO " + juce::String (lfoIndex + 1), [this, lfoIndex] { disconnect (lfoIndex); });
    }

    void LfoRings::toggleBypass (int lfoIndex)
    {
        // A ring that only shows because automation set its amount isn't stored as
        // connected; connect it so the grey ring stays put.
        connections.connect (lfoIndex, targetIndex);
        connections.setBypassed (lfoIndex, targetIndex, ! connections.isBypassed (lfoIndex, targetIndex));
        repaint();
    }

    void LfoRings::connect (int lfoIndex)
    {
        connections.connect (lfoIndex, targetIndex);
        repaint();
    }

    // Removing a ring also sets its amount to 0, so the knob stops moving.
    void LfoRings::disconnect (int lfoIndex)
    {
        auto& amount = *rings[static_cast<size_t> (lfoIndex)].amount;
        amount.beginChangeGesture();
        amount.setValueNotifyingHost (amount.convertTo0to1 (0.0f));
        amount.endChangeGesture();
        connections.disconnect (lfoIndex, targetIndex);
        repaint();
    }

    void LfoRings::setDropHighlight (bool shouldHighlight)
    {
        dropHighlight = shouldHighlight;
        repaint();
    }
}
