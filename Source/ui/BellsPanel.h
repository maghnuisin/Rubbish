#pragma once

#include "TwistBellControls.h"

#include <array>
#include <memory>

namespace rubbish
{
    /** The Notches panel: the three notches side by side, each a block of its
        coloured name over its Freq, Gain, Q, Move and Rate knobs. */
    class BellsPanel final : public juce::Component
    {
    public:
        explicit BellsPanel (juce::AudioProcessorValueTreeState& state);

        void paint (juce::Graphics& g) override;
        void resized() override;

    private:
        static constexpr int numBells = 3;
        static constexpr int blockGap = 14;

        std::array<std::unique_ptr<TwistBellControls>, numBells> bellBlocks;
    };
}
