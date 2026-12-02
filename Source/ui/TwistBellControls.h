#pragma once

#include "LabelledKnob.h"

#include <array>

namespace rubbish
{
    /** One Twist bell's controls in a row: its coloured name, then its Freq, Gain
        and Q knobs. (How the bell moves is set in the LFO section.) */
    class TwistBellControls final : public juce::Component
    {
    public:
        TwistBellControls (juce::AudioProcessorValueTreeState& state, int bellIndex);

        void resized() override;

        /** Columns: name, Freq, Gain, Q. */
        static constexpr int numColumns = 4;
        static std::array<juce::Rectangle<int>, numColumns> getColumns (juce::Rectangle<int> row);

        static const juce::StringArray& getColumnNames();

    private:
        static constexpr int nameWidth = 56;

        juce::Label nameLabel;
        LabelledKnob freqKnob;
        LabelledKnob gainKnob;
        LabelledKnob qKnob;
    };
}
