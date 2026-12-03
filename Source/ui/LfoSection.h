#pragma once

#include "LfoDragHandle.h"
#include "LfoPanel.h"

#include <array>
#include <memory>

namespace rubbish
{
    /** One LFO panel with a row of coloured tabs (prd.md "Compact layout"). Clicking
        a tab shows that LFO's controls; dragging a tab onto a knob connects that LFO.
        LFOs 5 and 6 can be added later by raising numLfos: the tabs share the row. */
    class LfoSection final : public juce::Component
    {
    public:
        LfoSection (juce::AudioProcessorValueTreeState& state, LfoShapeStore& shapes, LfoDisplaySource& positions,
                    LfoConnectionStore& connections);

        void paint (juce::Graphics& g) override;
        void resized() override;

        static constexpr int preferredWidth = 392;

    private:
        void showLfo (int lfoIndex);

        static constexpr int tabWidth = 70;
        static constexpr int tabGap = 4;

        std::array<std::unique_ptr<LfoPanel>, numLfos> panels;
        std::array<std::unique_ptr<LfoDragHandle>, numLfos> tabs;
    };
}
