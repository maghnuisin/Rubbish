#pragma once

#include "TwistBellControls.h"

#include <array>
#include <memory>

namespace rubbish
{
    /** The Bells table: three rows (one per bell, in its colour) of Freq, Gain and Q. */
    class BellsPanel final : public juce::Component
    {
    public:
        explicit BellsPanel (juce::AudioProcessorValueTreeState& state);

        void paint (juce::Graphics& g) override;
        void resized() override;

        static constexpr int preferredWidth = 300;

    private:
        static constexpr int numBells = 3;

        std::array<std::unique_ptr<TwistBellControls>, numBells> bellRows;
    };
}
