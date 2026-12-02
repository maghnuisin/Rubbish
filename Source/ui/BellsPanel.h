#pragma once

#include "TwistBellControls.h"

#include <array>
#include <memory>

namespace rubbish
{
    /** The Bells table: three rows (one per bell, in its colour) of Freq, Gain, Q,
        Move and Rate, with the column names shown once above the rows. */
    class BellsPanel final : public juce::Component
    {
    public:
        explicit BellsPanel (juce::AudioProcessorValueTreeState& state);

        void paint (juce::Graphics& g) override;
        void resized() override;

        static constexpr int preferredWidth = 420;

    private:
        static constexpr int numBells = 3;
        static constexpr int headerHeight = 18;

        void createColumnNames();

        juce::OwnedArray<juce::Label> columnNames;

        std::array<std::unique_ptr<TwistBellControls>, numBells> bellRows;
    };
}
