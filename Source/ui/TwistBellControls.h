#pragma once

#include "LabelledKnob.h"


namespace rubbish
{
    /** One notch's block: its coloured name, then its Freq, Gain and Q knobs, then
        two shortcuts to its own LFO (prd.md "Hybrid"): Move (the LFO's ring amount on
        this notch's Freq) and Rate (the LFO's Length or Speed, whichever its Sync
        calls for). The shortcuts are the same parameters the rings and LFO panel use,
        so every copy moves together. Each knob shows its own name. */
    class TwistBellControls final : public juce::Component
    {
    public:
        TwistBellControls (juce::AudioProcessorValueTreeState& state, int bellIndex);

        void paint (juce::Graphics& g) override;
        void resized() override;

    private:
        static constexpr int nameHeight = 18;
        static constexpr int nameIndent = 8; // room for the coloured edge

        // Freq, Gain and Q can carry LFO rings, so they get wider columns than Move and Rate.
        static constexpr int ringedColumnShare = 4;
        static constexpr int plainColumnShare = 3;

        void showSyncedRate (bool synced);

        const juce::Colour colour;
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
