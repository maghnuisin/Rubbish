#include "LfoRings.h"
#include "LfoColours.h"
#include "Parameters.h"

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
        const auto area = layout.sliderBounds.toFloat().reduced (10.0f); // LookAndFeel_V4 draws the knob 10 px inside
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

    void LfoRings::paintRing (juce::Graphics& g, int lfoIndex, int ringNumber) const
    {
        const auto params = knob.getRotaryParameters();
        const auto angleRange = params.endAngleRadians - params.startAngleRadians;
        const auto position = static_cast<float> (knob.valueToProportionOfLength (knob.getValue()));
        const auto amount = getAmount (lfoIndex);
        const auto unipolar = readValue (*rings[static_cast<size_t> (lfoIndex)].unipolar) >= 0.5f;
        const auto centre = getKnobCircle().getCentre();
        const auto radius = getRingRadius (ringNumber);
        const auto colour = getLfoColour (lfoIndex);

        auto arc = [&] (float from, float to, float alpha)
        {
            const auto a = params.startAngleRadians + angleRange * juce::jlimit (0.0f, 1.0f, from);
            const auto b = params.startAngleRadians + angleRange * juce::jlimit (0.0f, 1.0f, to);
            juce::Path path;
            path.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, juce::jmin (a, b), juce::jmax (a, b), true);
            g.setColour (colour.withAlpha (alpha));
            g.strokePath (path, juce::PathStrokeType (ringWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };

        arc (0.0f, 1.0f, 0.15f); // the ring's track, so a 0% ring is still visible
        arc (position, position + amount, 1.0f);

        if (! unipolar)
            arc (position, position - amount, 0.45f);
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

            if (std::abs (distance - getRingRadius (ringNumber)) <= 0.5f * (ringWidth + ringGap) + 0.75f)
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
        setTooltip (lfo >= 0 ? describe (lfo) + "  (drag to change, right-click to remove)" : juce::String());
        setMouseCursor (lfo >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor);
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
        amountAtDragStart = getAmount (lfo);
        rings[static_cast<size_t> (lfo)].amount->beginChangeGesture();
    }

    void LfoRings::mouseDrag (const juce::MouseEvent& event)
    {
        if (draggedLfo < 0)
            return;

        const auto scale = event.mods.isShiftDown() || event.mods.isCommandDown() || event.mods.isCtrlDown() ? 0.1f : 1.0f;
        const auto change = -static_cast<float> (event.getDistanceFromDragStartY()) * scale / dragPixelsForFullRange;
        auto& amount = *rings[static_cast<size_t> (draggedLfo)].amount;
        amount.setValueNotifyingHost (amount.convertTo0to1 (juce::jlimit (-1.0f, 1.0f, amountAtDragStart + change) * 100.0f));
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
