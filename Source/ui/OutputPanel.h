#pragma once

#include "PanelStyle.h"
#include "LabelledKnob.h"
#include "LevelMeter.h"

namespace rubbish
{
    /** Dynamics Restore, Spread, Mix and Output knobs, the Auto Gain and Delta
        toggles, and the output level meter. */
    class OutputPanel final : public juce::Component
    {
    public:
        OutputPanel (juce::AudioProcessorValueTreeState& state, LevelMeterSource& outputLevel);

        void paint (juce::Graphics& g) override;
        void resized() override;

        /** Width of everything but the knobs: frame padding and the meter. */
        static constexpr int fixedWidth = 3 * panelStyle::padding + LevelMeter::preferredWidth;

    private:
        void layOutKnobs (juce::Rectangle<int> area);
        void layOutToggles (juce::Rectangle<int> area);

        static constexpr int togglesHeight = 22;

        LabelledKnob dynamicsRestoreKnob;
        LabelledKnob spreadKnob;
        LabelledKnob mixKnob;
        LabelledKnob outputKnob;
        juce::TextButton autoGainButton { "Auto Gain" };
        juce::TextButton deltaButton { "Delta" };
        LevelMeter meter;

        juce::AudioProcessorValueTreeState::ButtonAttachment autoGainAttachment;
        juce::AudioProcessorValueTreeState::ButtonAttachment deltaAttachment;
    };
}
