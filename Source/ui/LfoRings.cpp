#include "LfoRings.h"
#include "LfoColours.h"
#include "Parameters.h"
#include "RingedKnobLookAndFeel.h"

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
        startTimerHz (15);
    }

    // Repaint only when something a ring shows has changed.
    void LfoRings::timerCallback()
    {
        if (const auto now = fingerprint(); now != lastFingerprint)
        {
            lastFingerprint = now;
            repaint();
        }
    }

    juce::uint64 LfoRings::fingerprint() const
    {
        auto hash = static_cast<juce::uint64> (juce::roundToInt (knob.valueToProportionOfLength (knob.getValue()) * 10000.0));

        for (int lfo = 0; lfo < numLfos; ++lfo)
        {
            hash = hash * 1000003u + static_cast<juce::uint64> (juce::roundToInt (getAmount (lfo) * 1000.0f) + 2000);
            hash = hash * 31u + (isVisible (lfo) ? 1u : 0u) + (readValue (*rings[static_cast<size_t> (lfo)].unipolar) >= 0.5f ? 2u : 0u);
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
        const auto area = layout.sliderBounds.toFloat().reduced (RingedKnobLookAndFeel::totalKnobInset);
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
            g.drawEllipse (getKnobCircle().expanded (firstRingGap + 4.0f * (ringWidth + ringGap)), 1.5f);
        }

        int ringNumber = 0;

        for (int lfo = 0; lfo < numLfos; ++lfo)
            if (isVisible (lfo))
                paintRing (g, lfo, ringNumber++);

        if (draggedLfo >= 0)
            paintDragReadout (g);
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

    // Where around the knob the mouse is, as a proportion of the knob's travel (0..1).
    // In the gap at the bottom, it picks whichever end is nearer.
    float LfoRings::proportionAt (juce::Point<float> position) const
    {
        const auto params = knob.getRotaryParameters();
        const auto centre = getKnobCircle().getCentre();
        auto angle = std::atan2 (position.x - centre.x, centre.y - position.y); // clockwise from 12 o'clock

        while (angle < params.startAngleRadians)
            angle += juce::MathConstants<float>::twoPi;

        const auto range = params.endAngleRadians - params.startAngleRadians;

        if (angle <= params.endAngleRadians)
            return (angle - params.startAngleRadians) / range;

        const auto pastEnd = angle - params.endAngleRadians;
        const auto beforeStart = params.startAngleRadians + juce::MathConstants<float>::twoPi - angle;
        return pastEnd < beforeStart ? 1.0f : 0.0f;
    }

    void LfoRings::paintRing (juce::Graphics& g, int lfoIndex, int ringNumber) const
    {
        const auto position = getKnobPosition();
        const auto amount = getAmount (lfoIndex);
        const auto unipolar = readValue (*rings[static_cast<size_t> (lfoIndex)].unipolar) >= 0.5f;
        const auto centre = getKnobCircle().getCentre();
        const auto radius = getRingRadius (ringNumber);
        const auto colour = getLfoColour (lfoIndex);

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
        g.setColour (getLfoColour (draggedLfo));
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (describe (draggedLfo), getLocalBounds().removeFromTop (14), juce::Justification::centred);
    }

    juce::String LfoRings::describe (int lfoIndex) const
    {
        const auto percent = juce::roundToInt (getAmount (lfoIndex) * 100.0f);
        return "LFO " + juce::String (lfoIndex + 1) + ": " + (percent > 0 ? "+" : "") + juce::String (percent) + "%";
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

    bool LfoRings::hitTest (int x, int y)
    {
        return findRingAt ({ static_cast<float> (x), static_cast<float> (y) }) >= 0;
    }

    void LfoRings::mouseMove (const juce::MouseEvent& event)
    {
        const auto lfo = findRingAt (event.position);
        setTooltip (lfo >= 0 ? describe (lfo) + "  (drag around the knob to set where it reaches, right-click to remove)"
                             : juce::String());
        setMouseCursor (lfo >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    }

    void LfoRings::mouseExit (const juce::MouseEvent&)
    {
        setMouseCursor (juce::MouseCursor::NormalCursor);
    }

    void LfoRings::mouseDown (const juce::MouseEvent& event)
    {
        const auto lfo = findRingAt (event.position);

        if (lfo < 0)
            return;

        if (event.mods.isPopupMenu())
        {
            showRemoveMenu (lfo);
            return;
        }

        draggedLfo = lfo;
        rings[static_cast<size_t> (lfo)].amount->beginChangeGesture();
        repaint(); // shows the amount while dragging
    }

    void LfoRings::mouseDrag (const juce::MouseEvent& event)
    {
        if (draggedLfo < 0)
            return;

        // The solid end dot follows the mouse around the knob.
        const auto newAmount = juce::jlimit (-1.0f, 1.0f, proportionAt (event.position) - getKnobPosition());
        auto& amount = *rings[static_cast<size_t> (draggedLfo)].amount;
        amount.setValueNotifyingHost (amount.convertTo0to1 (newAmount * 100.0f));
        repaint();
    }

    void LfoRings::mouseUp (const juce::MouseEvent&)
    {
        if (draggedLfo >= 0)
            rings[static_cast<size_t> (draggedLfo)].amount->endChangeGesture();

        draggedLfo = -1;
        repaint();
    }

    void LfoRings::showRemoveMenu (int lfoIndex)
    {
        juce::PopupMenu menu;
        menu.addItem ("Remove LFO " + juce::String (lfoIndex + 1), [this, lfoIndex] { disconnect (lfoIndex); });
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this));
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
