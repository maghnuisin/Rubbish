#pragma once

#include "LfoShapeStore.h"
#include "dsp/LfoDisplaySource.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <array>

namespace rubbish
{
    /** One LFO's drawable display, Serum-style.

        Click an empty spot to add a point; drag a point to move it; double-click a
        point to delete it. Each sloping section has a handle half way along: drag it
        up or down to bend the section, double-click it to straighten. Points snap
        across time to the LFO's Grid (hold Shift to ignore it). A moving dot shows
        where the LFO is now. Faint lines mark beats and bars when Sync is on.
        In Random mode it shows the recent wander and can't be drawn on. */
    class LfoDisplay final : public juce::Component,
                             private juce::ChangeListener,
                             private juce::Timer
    {
    public:
        LfoDisplay (juce::AudioProcessorValueTreeState& state, LfoShapeStore& shapes,
                    LfoDisplaySource& positions, int lfoIndex);
        ~LfoDisplay() override;

        void paint (juce::Graphics& g) override;
        void mouseMove (const juce::MouseEvent& event) override;
        void mouseDown (const juce::MouseEvent& event) override;
        void mouseDrag (const juce::MouseEvent& event) override;
        void mouseUp (const juce::MouseEvent& event) override;
        void mouseDoubleClick (const juce::MouseEvent& event) override;

    private:
        enum class DragTarget { none, point, bend };

        void changeListenerCallback (juce::ChangeBroadcaster*) override;
        void timerCallback() override;

        juce::Rectangle<float> getPlotArea() const;
        juce::Point<float> toScreen (float x, float y) const;
        juce::Point<float> toShape (juce::Point<float> screen) const;
        float getReachX() const;
        float getReachY() const;
        bool isRandomMode() const;
        int getGridDivisions() const;
        double getLengthInBeats() const;

        void paintBackground (juce::Graphics& g, juce::Rectangle<float> area) const;
        void paintBeatLines (juce::Graphics& g, juce::Rectangle<float> area) const;
        void paintGridLines (juce::Graphics& g, juce::Rectangle<float> area) const;
        void paintShape (juce::Graphics& g) const;
        void paintPointsAndHandles (juce::Graphics& g) const;
        void paintPlayDot (juce::Graphics& g) const;
        void paintRandomTrace (juce::Graphics& g, juce::Rectangle<float> area) const;

        void startPointDrag (int pointIndex);
        void dragPoint (juce::Point<float> shapePosition, bool ignoreGrid);
        void dragBend (const juce::MouseEvent& event);
        void commit();

        static constexpr int refreshRateHz = 30;
        static constexpr float pointRadius = 4.0f;
        static constexpr float handleRadius = 3.5f;
        static constexpr float grabRadiusPixels = 8.0f;
        static constexpr float bendPixelsForFullRange = 90.0f;
        static constexpr int randomHistoryLength = 120; // four seconds at 30 Hz

        LfoShapeStore& store;
        LfoDisplaySource& source;
        const int lfoIndex;
        const juce::Colour colour;

        juce::RangedAudioParameter& modeParameter;
        juce::RangedAudioParameter& gridParameter;
        juce::RangedAudioParameter& syncParameter;
        juce::RangedAudioParameter& lengthParameter;

        LfoShape shape;
        DragTarget dragTarget = DragTarget::none;
        int dragIndex = -1;
        float bendAtDragStart = 0.0f;
        int hoverPoint = -1;
        int justAddedPoint = -1; // so double-clicking an empty spot adds a point rather than adding and deleting it
        bool editStarted = false;
        int hoverHandle = -1;

        std::array<float, randomHistoryLength> randomHistory {};
        int randomHistoryStart = 0;
    };
}
