#pragma once

#include "LabelledKnob.h"

#include <array>

namespace rubbish
{
    /** One Twist bell's controls in a row: its coloured name, then its Freq, Gain
        and Q knobs, then two shortcuts to its own LFO (prd.md "Hybrid"): Move (the
        LFO's ring amount on this bell's Freq) and Rate (the LFO's Length or Speed,
        whichever its Sync calls for). The shortcuts are the same parameters the
        rings and LFO panel use, so every copy moves together. */
    class TwistBellControls final : public juce::Component
    {
    public:
        TwistBellControls (juce::AudioProcessorValueTreeState& state, int bellIndex);

        void resized() override;

        /** Columns: name, Freq, Gain, Q, Move, Rate. */
        static constexpr int numColumns = 6;
        static std::array<juce::Rectangle<int>, numColumns> getColumns (juce::Rectangle<int> row);

        static const juce::StringArray& getColumnNames();

    private:
        static constexpr int nameWidth = 56;

        void showSyncedRate (bool synced);

        juce::Label nameLabel;
        LabelledKnob freqKnob;
        LabelledKnob gainKnob;
        LabelledKnob qKnob;
        LabelledKnob moveKnob;
        LabelledKnob lengthKnob; // Rate while the LFO's Sync is on
        LabelledKnob speedKnob;  // Rate while it is off
        juce::ParameterAttachment syncWatcher;
    };
}
