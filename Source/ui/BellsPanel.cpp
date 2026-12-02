#include "BellsPanel.h"
#include "PanelStyle.h"

namespace rubbish
{
    BellsPanel::BellsPanel (juce::AudioProcessorValueTreeState& state)
    {
        createColumnNames();

        for (int bell = 0; bell < numBells; ++bell)
        {
            bellRows[static_cast<size_t> (bell)] = std::make_unique<TwistBellControls> (state, bell);
            addAndMakeVisible (*bellRows[static_cast<size_t> (bell)]);
        }
    }

    void BellsPanel::createColumnNames()
    {
        for (const auto& name : TwistBellControls::getColumnNames())
        {
            auto* label = columnNames.add (std::make_unique<juce::Label> (juce::String(), name));
            label->setJustificationType (juce::Justification::centred);
            label->setFont (juce::FontOptions (14.0f));
            label->setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.7f));
            addAndMakeVisible (label);
        }
    }

    void BellsPanel::paint (juce::Graphics& g)
    {
        panelStyle::drawFrame (g, getLocalBounds(), "Bells");
    }

    void BellsPanel::resized()
    {
        auto area = panelStyle::getContentArea (getLocalBounds());
        const auto columns = TwistBellControls::getColumns (area.removeFromTop (headerHeight));

        for (size_t i = 0; i < columns.size(); ++i)
            columnNames[static_cast<int> (i)]->setBounds (columns[i]);

        const auto rowHeight = area.getHeight() / numBells;

        for (auto& row : bellRows)
            row->setBounds (area.removeFromTop (rowHeight));
    }
}
