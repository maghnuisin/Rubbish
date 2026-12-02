#pragma once

#include "LfoConnectionStore.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <array>

namespace rubbish
{
    /** The coloured LFO rings drawn around one knob, one ring per connected LFO.
        Each ring's arc runs from the knob's position to where the LFO can push it
        (a fainter arc the other way when the LFO swings both ways).

        Drag a ring up or down to set its amount; hover to see it; right-click to
        remove it. Only the rings themselves catch the mouse, so the knob in the
        middle still works normally. */
    class LfoRings final : public juce::Component,
                           public juce::SettableTooltipClient,
                           private juce::Timer
    {
    public:
        LfoRings (juce::AudioProcessorValueTreeState& state, LfoConnectionStore& connections,
                  juce::Slider& knob, int targetIndex);

        /** Connects an LFO dropped on the knob. */
        void connect (int lfoIndex);

        /** Highlights the knob while an LFO is dragged over it. */
        void setDropHighlight (bool shouldHighlight);

        void paint (juce::Graphics& g) override;
        bool hitTest (int x, int y) override;
        void mouseMove (const juce::MouseEvent& event) override;
        void mouseExit (const juce::MouseEvent& event) override;
        void mouseDown (const juce::MouseEvent& event) override;
        void mouseDrag (const juce::MouseEvent& event) override;
        void mouseUp (const juce::MouseEvent& event) override;

    private:
        struct RingParameters
        {
            juce::RangedAudioParameter* amount;
            juce::RangedAudioParameter* unipolar;
        };

        void timerCallback() override;

        juce::Rectangle<float> getKnobCircle() const;
        float getRingRadius (int ringNumber) const;
        bool isVisible (int lfoIndex) const;
        float getAmount (int lfoIndex) const;
        int findRingAt (juce::Point<float> position) const;
        void paintRing (juce::Graphics& g, int lfoIndex, int ringNumber) const;
        void paintDragReadout (juce::Graphics& g) const;
        void showRemoveMenu (int lfoIndex);
        void disconnect (int lfoIndex);
        juce::String describe (int lfoIndex) const;
        juce::uint64 fingerprint() const;

        // Four rings fit inside the 10 px margin LookAndFeel_V4 leaves around a knob.
        static constexpr float ringWidth = 1.75f;
        static constexpr float ringGap = 0.5f;
        static constexpr float firstRingGap = 1.25f;
        static constexpr float dragPixelsForFullRange = 150.0f;

        LfoConnectionStore& connections;
        juce::Slider& knob;
        const int targetIndex;
        std::array<RingParameters, numLfos> rings;

        int draggedLfo = -1;
        float amountAtDragStart = 0.0f;
        bool dropHighlight = false;
        juce::uint64 lastFingerprint = 0;
    };
}
