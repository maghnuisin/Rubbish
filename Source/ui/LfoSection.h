#pragma once

#include "LfoPanel.h"

#include <array>
#include <memory>

namespace rubbish
{
    /** The LFO panels side by side, all visible at once (no tabs). The panels share
        the width equally, so LFOs 5 and 6 can be added later by raising numLfos and
        widening the window; each panel lays out down to LfoPanel::minimumWidth. */
    class LfoSection final : public juce::Component
    {
    public:
        LfoSection (juce::AudioProcessorValueTreeState& state, LfoShapeStore& shapes, LfoDisplaySource& positions,
                    LfoConnectionStore& connections);

        void resized() override;

    private:
        static constexpr int panelGap = 8;

        std::array<std::unique_ptr<LfoPanel>, numLfos> panels;
    };
}
