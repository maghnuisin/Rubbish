#pragma once

#include "LabelledKnob.h"
#include "LfoDisplay.h"
#include "LfoDragHandle.h"

namespace rubbish
{
    /** Everything for one LFO, all visible at once: the drag handle and Undo,
        the drawable display, the Mode / Shape / Grid menus, Sync and Unipolar,
        the Length (or Speed), Start, Smooth, Jitter and Offset knobs, and a line
        saying which knobs it is connected to. */
    class LfoPanel final : public juce::Component,
                           private juce::ChangeListener,
                           private juce::Timer
    {
    public:
        LfoPanel (juce::AudioProcessorValueTreeState& state, LfoShapeStore& shapes, LfoDisplaySource& positions,
                  LfoConnectionStore& connections, int lfoIndex);
        ~LfoPanel() override;

        void paint (juce::Graphics& g) override;
        void resized() override;

        /** Narrowest width the panel still lays out well in (6 LFOs at the current window size). */
        static constexpr int minimumWidth = 200;

    private:
        void changeListenerCallback (juce::ChangeBroadcaster*) override;
        void timerCallback() override;

        void configureButtons();
        void showStartingShapeMenu();
        void showSyncedLength (bool synced);
        void refreshUndoButton();
        void refreshConnectionsText();
        void layOutMenuRow (juce::Rectangle<int> area);
        void layOutKnobRow (juce::Rectangle<int> area);

        static constexpr int headerHeight = 24;
        static constexpr int rowHeight = 24;
        static constexpr int knobRowHeight = 88;
        static constexpr int connectionsHeight = 16;
        static constexpr int gap = 6;

        juce::AudioProcessorValueTreeState& state;
        LfoShapeStore& shapes;
        LfoConnectionStore& connections;
        const int lfoIndex;

        LfoDragHandle handle;
        juce::TextButton undoButton { "Undo" };
        LfoDisplay display;
        juce::ComboBox modeMenu;
        juce::TextButton shapeButton { "Shape" };
        juce::ComboBox gridMenu;
        juce::TextButton syncButton { "Sync" };
        juce::TextButton unipolarButton { "Unipolar" };
        LabelledKnob lengthKnob;
        LabelledKnob speedKnob;
        LabelledKnob startKnob;
        LabelledKnob smoothKnob;
        LabelledKnob jitterKnob;
        LabelledKnob offsetKnob;
        juce::Label connectionsLabel;

        juce::AudioProcessorValueTreeState::ComboBoxAttachment modeAttachment;
        juce::AudioProcessorValueTreeState::ComboBoxAttachment gridAttachment;
        juce::AudioProcessorValueTreeState::ButtonAttachment syncAttachment;
        juce::AudioProcessorValueTreeState::ButtonAttachment unipolarAttachment;
        juce::ParameterAttachment syncWatcher;
    };
}
