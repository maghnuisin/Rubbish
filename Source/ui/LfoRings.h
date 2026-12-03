#pragma once

#include "RingedKnobLookAndFeel.h"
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

        With one LFO on the knob, the knob's own position dot is the handle: pull it
        up or down to set the amount. With two or more, grab each ring instead.
        Dragging down shrinks the amount to 0% and then grows it the opposite way,
        in one motion (Shift for fine). Hover to see the amount. A bypassed ring is
        grey and moves nothing. Everywhere else the mouse goes through to the knob;
        right-clicking anywhere on the knob opens showLfoMenu(). */
    class LfoRings final : public juce::Component,
                           public juce::SettableTooltipClient,
                           private juce::Timer
    {
    public:
        LfoRings (juce::AudioProcessorValueTreeState& state, LfoConnectionStore& connections,
                  juce::Slider& knob, int targetIndex);

        /** Connects an LFO dropped on the knob. */
        void connect (int lfoIndex);

        /** For each LFO on this knob: Bypass (ticked when bypassed) and Remove. */
        void showLfoMenu();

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
        void colourKnobPointer();
        void publishRingCount();

        juce::Rectangle<float> getKnobCircle() const;
        juce::Rectangle<float> getRingsOuterCircle() const;
        float getRingRadius (int ringNumber) const;
        bool isVisible (int lfoIndex) const;
        float getAmount (int lfoIndex) const;
        int findRingAt (juce::Point<float> position) const;
        int findHandleAt (juce::Point<float> position) const;
        int countVisible() const;
        int findOnlyVisible() const;
        juce::Point<float> getKnobDotCentre() const;
        float getKnobDotRadius() const;
        void setHoveredHandle (int lfoIndex);
        void paintDotHighlight (juce::Graphics& g) const;
        void paintRing (juce::Graphics& g, int lfoIndex, int ringNumber) const;
        void paintEndDot (juce::Graphics& g, juce::Point<float> centre, float radius, float proportion,
                          juce::Colour colour, bool solid) const;
        float angleForProportion (float proportion) const;
        float getKnobPosition() const;
        juce::Colour getRingColour (int lfoIndex) const;
        void paintDragReadout (juce::Graphics& g) const;
        void addLfoToMenu (juce::PopupMenu& menu, int lfoIndex);
        void toggleBypass (int lfoIndex);
        void disconnect (int lfoIndex);
        juce::String describe (int lfoIndex) const;
        juce::uint64 fingerprint() const;

        static constexpr float ringWidth = RingedKnobLookAndFeel::ringWidth;
        static constexpr float ringGap = RingedKnobLookAndFeel::ringGap;
        static constexpr float firstRingGap = RingedKnobLookAndFeel::firstRingGap;
        static constexpr float endDotRadius = 3.0f;
        static constexpr float pixelsForFullAmount = 150.0f; // dragging this far up goes from 0% to +100%
        static constexpr float fineDragScale = 0.1f;
        static constexpr float dotGrabMargin = 3.0f; // pixels around the knob's dot that still grab it

        LfoConnectionStore& connections;
        juce::Slider& knob;
        const int targetIndex;
        std::array<RingParameters, numLfos> rings;

        int draggedLfo = -1;
        int hoveredLfo = -1;
        float dragAmount = 0.0f; // kept unrounded, so slow drags still add up
        float lastDragY = 0.0f;
        bool dropHighlight = false;
        juce::uint64 lastFingerprint = 0;
    };
}
