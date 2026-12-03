#pragma once

#include "LabelledKnob.h"
#include "LfoDisplay.h"

namespace rubbish
{
    /** Everything for one LFO, shown when its tab is chosen: Undo (in the tab row,
        whose left part the tabs cover), the drawable display, the Mode / Shape / Grid
        menus, Sync and Unipolar,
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

        void resized() override;

        /** Height of the top row, shared with the LFO tabs (left) and Undo (right). */
        static constexpr int tabRowHeight = 22;

    private:
        void changeListenerCallback (juce::ChangeBroadcaster*) override;
        void timerCallback() override;

        void configureButtons();
        void showStartingShapeMenu();
        void showSyncedLength (bool synced);
        void refreshUndoButton();
        void refreshConnectionsText();
        void layOutButtonRow (juce::Rectangle<int> area);
        void layOutKnobRow (juce::Rectangle<int> area);

        static constexpr int undoWidth = 52;
        static constexpr int buttonRowHeight = 20;
        static constexpr int knobRowHeight = 74;
        static constexpr int connectionsHeight = 12;
        static constexpr int gap = 5;

        juce::AudioProcessorValueTreeState& state;
        LfoShapeStore& shapes;
        LfoConnectionStore& connections;
        const int lfoIndex;

        juce::TextButton undoButton { "Undo" };
        LfoDisplay display;
        juce::ComboBox modeMenu;
        juce::TextButton shapeButton { "Shape" };
        juce::ComboBox gridMenu;
        juce::TextButton syncButton { "Sync" };
        juce::TextButton unipolarButton { "Uni" };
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
