#include "LfoSection.h"

namespace rubbish
{
    LfoSection::LfoSection (juce::AudioProcessorValueTreeState& state, LfoShapeStore& shapes,
                            LfoDisplaySource& positions, LfoConnectionStore& connections)
    {
        for (int lfo = 0; lfo < numLfos; ++lfo)
        {
            panels[static_cast<size_t> (lfo)] = std::make_unique<LfoPanel> (state, shapes, positions, connections, lfo);
            addAndMakeVisible (*panels[static_cast<size_t> (lfo)]);
        }
    }

    void LfoSection::resized()
    {
        auto area = getLocalBounds();
        const auto width = (area.getWidth() - panelGap * (numLfos - 1)) / numLfos;
        jassert (width >= LfoPanel::minimumWidth);

        for (auto& panel : panels)
        {
            panel->setBounds (area.removeFromLeft (width));
            area.removeFromLeft (panelGap);
        }
    }
}
