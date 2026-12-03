#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace rubbish
{
    /** One coloured "LFO n" tab above the LFO panel. Click it to show that LFO in
        the panel; drag it onto a knob to connect that LFO to the knob. */
    class LfoDragHandle final : public juce::Component,
                                public juce::SettableTooltipClient
    {
    public:
        explicit LfoDragHandle (int lfoIndex);

        /** Called when the tab is clicked (not dragged). */
        std::function<void()> onSelect;

        /** The chosen tab is lit in its LFO's colour. */
        void setSelected (bool shouldBeSelected);

        void paint (juce::Graphics& g) override;
        void mouseDrag (const juce::MouseEvent& event) override;
        void mouseUp (const juce::MouseEvent& event) override;

    private:
        void paintGripDots (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour dotColour) const;

        static constexpr int dragThreshold = 4; // pixels before a click becomes a drag

        const int lfoIndex;
        const juce::Colour colour;
        bool selected = false;
    };
}
