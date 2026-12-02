#include "BellsPanel.h"
#include "PanelStyle.h"

namespace rubbish
{
    BellsPanel::BellsPanel (juce::AudioProcessorValueTreeState& state)
    {
        for (int bell = 0; bell < numBells; ++bell)
        {
            bellRows[static_cast<size_t> (bell)] = std::make_unique<TwistBellControls> (state, bell);
            addAndMakeVisible (*bellRows[static_cast<size_t> (bell)]);
        }
    }

    void BellsPanel::paint (juce::Graphics& g)
    {
        panelStyle::drawFrame (g, getLocalBounds(), "Bells");
    }

    void BellsPanel::resized()
    {
        auto area = panelStyle::getContentArea (getLocalBounds());
        const auto rowHeight = area.getHeight() / numBells;

        for (auto& row : bellRows)
            row->setBounds (area.removeFromTop (rowHeight));
    }
}
