#include "BellsPanel.h"
#include "RubbishFonts.h"
#include "RubbishPalette.h"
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
            auto* label = columnNames.add (std::make_unique<juce::Label> (juce::String(), name.toUpperCase()));
            label->setJustificationType (juce::Justification::centred);
            label->setFont (fonts::mono (11.0f));
            label->setColour (juce::Label::textColourId, palette::label);
            addAndMakeVisible (label);
        }
    }

    void BellsPanel::paint (juce::Graphics& g)
    {
        panelStyle::drawFrame (g, getLocalBounds(), "Notches");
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
