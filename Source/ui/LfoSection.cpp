#include "LfoSection.h"
#include "PanelStyle.h"

namespace rubbish
{
    LfoSection::LfoSection (juce::AudioProcessorValueTreeState& state, LfoShapeStore& shapes,
                            LfoDisplaySource& positions, LfoConnectionStore& connections)
    {
        // Panels first, so the tabs (which share the panels' top row) sit in front of them.
        for (int lfo = 0; lfo < numLfos; ++lfo)
        {
            auto& panel = panels[static_cast<size_t> (lfo)];
            panel = std::make_unique<LfoPanel> (state, shapes, positions, connections, lfo);
            addChildComponent (*panel);
        }

        for (int lfo = 0; lfo < numLfos; ++lfo)
        {
            auto& tab = tabs[static_cast<size_t> (lfo)];
            tab = std::make_unique<LfoDragHandle> (lfo);
            tab->onSelect = [this, lfo] { showLfo (lfo); };
            addAndMakeVisible (*tab);
        }

        showLfo (0);
    }

    void LfoSection::showLfo (int lfoIndex)
    {
        jassert (juce::isPositiveAndBelow (lfoIndex, numLfos));

        for (int lfo = 0; lfo < numLfos; ++lfo)
        {
            panels[static_cast<size_t> (lfo)]->setVisible (lfo == lfoIndex);
            tabs[static_cast<size_t> (lfo)]->setSelected (lfo == lfoIndex);
        }
    }

    void LfoSection::paint (juce::Graphics& g)
    {
        panelStyle::drawPanel (g, getLocalBounds(), false); // no screws: the tabs sit in the corner
    }

    void LfoSection::resized()
    {
        const auto area = getLocalBounds().reduced (panelStyle::padding);

        for (auto& panel : panels)
            panel->setBounds (area);

        auto tabRow = area.withHeight (LfoPanel::tabRowHeight);

        for (auto& tab : tabs)
        {
            tab->setBounds (tabRow.removeFromLeft (tabWidth));
            tabRow.removeFromLeft (tabGap);
        }
    }
}
