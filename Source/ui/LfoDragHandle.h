#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace rubbish
{
    /** The coloured "LFO n" tab at the top of an LFO panel. Drag it onto a knob
        to connect that LFO to the knob. */
    class LfoDragHandle final : public juce::Component,
                                public juce::SettableTooltipClient
    {
    public:
        explicit LfoDragHandle (int lfoIndex);

        void paint (juce::Graphics& g) override;
        void mouseDrag (const juce::MouseEvent& event) override;

    private:
        void paintGripDots (juce::Graphics& g, juce::Rectangle<float> area) const;
        const int lfoIndex;
        const juce::Colour colour;
    };
}
