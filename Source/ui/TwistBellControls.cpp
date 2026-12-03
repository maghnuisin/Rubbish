#include "TwistBellControls.h"
#include "RubbishFonts.h"
#include "RubbishPalette.h"
#include "Parameters.h"
#include "TwistColours.h"

namespace rubbish
{
    TwistBellControls::TwistBellControls (juce::AudioProcessorValueTreeState& state, int bellIndex)
        : freqKnob (state, getTwistBellIDs (bellIndex).freq, "Freq"),
          gainKnob (state, getTwistBellIDs (bellIndex).gain, "Gain"),
          qKnob (state, getTwistBellIDs (bellIndex).q, "Q"),
          moveKnob (state, getModAmountID (bellIndex, bellFreqTarget (bellIndex)), "Move"),
          lengthKnob (state, getLfoIDs (bellIndex).speedSync, "Length"),
          speedKnob (state, getLfoIDs (bellIndex).speedFree, "Speed"),
          syncWatcher (*state.getParameter (getLfoIDs (bellIndex).sync), [this] (float value) { showSyncedRate (value >= 0.5f); })
    {
        nameLabel.setText ("Notch " + juce::String (bellIndex + 1), juce::dontSendNotification);
        nameLabel.setColour (juce::Label::textColourId, getTwistBellColour (bellIndex));
        nameLabel.setFont (fonts::marker (17.0f));
        addAndMakeVisible (nameLabel);

        for (auto* knob : { &freqKnob, &gainKnob, &qKnob, &moveKnob, &lengthKnob, &speedKnob })
        {
            knob->hideName(); // the Bells table shows the column names once, above the rows
            addAndMakeVisible (knob);
        }

        moveKnob.showSweepFromCentre (getTwistBellColour (bellIndex));
        syncWatcher.sendInitialUpdate();
    }

    void TwistBellControls::showSyncedRate (bool synced)
    {
        lengthKnob.setVisible (synced);
        speedKnob.setVisible (! synced);
    }

    const juce::StringArray& TwistBellControls::getColumnNames()
    {
        static const juce::StringArray names { "", "Freq", "Gain", "Q", "Move", "Rate" };
        return names;
    }

    std::array<juce::Rectangle<int>, TwistBellControls::numColumns> TwistBellControls::getColumns (juce::Rectangle<int> row)
    {
        std::array<juce::Rectangle<int>, numColumns> columns;
        columns[0] = row.removeFromLeft (nameWidth);
        const auto knobWidth = row.getWidth() / (numColumns - 1);

        for (size_t i = 1; i < numColumns; ++i)
            columns[i] = i == numColumns - 1 ? row : row.removeFromLeft (knobWidth);

        return columns;
    }

    void TwistBellControls::resized()
    {
        const auto columns = getColumns (getLocalBounds());
        nameLabel.setBounds (columns[0]);

        LabelledKnob* knobs[] { &freqKnob, &gainKnob, &qKnob, &moveKnob, &lengthKnob };
        for (size_t i = 0; i < std::size (knobs); ++i)
            knobs[i]->setBounds (columns[i + 1].reduced (2, 0));

        speedKnob.setBounds (lengthKnob.getBounds());
    }
}
