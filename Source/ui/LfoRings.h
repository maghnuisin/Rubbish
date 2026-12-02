#pragma once

#include "LfoConnectionStore.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <array>

namespace rubbish
{
    /** The coloured LFO rings drawn around one knob, one ring per connected LFO.
        Each ring's bright arc shows the whole stretch the LFO sweeps the knob over,
        with a dot at each end: a solid dot at the end you drag, and a hollow dot at
        the other end (the knob's own position when the LFO is Unipolar).

        Grab a ring and drag around the knob: the solid end follows the mouse.
        Hover to see the amount; right-click to remove. Only the rings themselves
        catch the mouse, so the knob in the middle still works normally. */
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
        void paintEndDot (juce::Graphics& g, juce::Point<float> centre, float radius, float proportion,
                          juce::Colour colour, bool solid) const;
        float angleForProportion (float proportion) const;
        float proportionAt (juce::Point<float> position) const;
        float getKnobPosition() const;
        void paintDragReadout (juce::Graphics& g) const;
        void showRemoveMenu (int lfoIndex);
        void disconnect (int lfoIndex);
        juce::String describe (int lfoIndex) const;
        juce::uint64 fingerprint() const;

        // Four rings fit in the space RingedKnobLookAndFeel leaves around a knob.
        static constexpr float ringWidth = 3.0f;
        static constexpr float ringGap = 0.75f;
        static constexpr float firstRingGap = 1.0f;
        static constexpr float endDotRadius = 3.5f;

        LfoConnectionStore& connections;
        juce::Slider& knob;
        const int targetIndex;
        std::array<RingParameters, numLfos> rings;

        int draggedLfo = -1;
        bool dropHighlight = false;
        juce::uint64 lastFingerprint = 0;
    };
}
