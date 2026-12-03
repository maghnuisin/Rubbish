#include "BellsPanel.h"
#include "PanelStyle.h"

namespace rubbish
{
    BellsPanel::BellsPanel (juce::AudioProcessorValueTreeState& state)
    {
        for (int bell = 0; bell < numBells; ++bell)
        {
            bellBlocks[static_cast<size_t> (bell)] = std::make_unique<TwistBellControls> (state, bell);
            addAndMakeVisible (*bellBlocks[static_cast<size_t> (bell)]);
        }
    }

    void BellsPanel::paint (juce::Graphics& g)
    {
        panelStyle::drawFrame (g, getLocalBounds(), "Notches");
    }

    void BellsPanel::resized()
    {
        auto area = panelStyle::getContentArea (getLocalBounds());
        const auto width = (area.getWidth() - blockGap * (numBells - 1)) / numBells;

        for (auto& block : bellBlocks)
        {
            block->setBounds (area.removeFromLeft (width));
            area.removeFromLeft (blockGap);
        }
    }
}
