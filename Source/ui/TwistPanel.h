#pragma once

#include "TwistDisplay.h"

namespace rubbish
{
    /** The Twist strip across the top of the window: the moving display filling it,
        with the Twist on/off toggle at the top. */
    class TwistPanel final : public juce::Component
    {
    public:
        TwistPanel (juce::AudioProcessorValueTreeState& state, TwistDisplaySource& bellPositions);

        void paint (juce::Graphics& g) override;
        void resized() override;

    private:
        static constexpr int toggleWidth = 64;
        static constexpr int toggleHeight = 20;

        TwistDisplay display;
        juce::TextButton twistButton { "On" };
        juce::AudioProcessorValueTreeState::ButtonAttachment twistAttachment;
    };
}
