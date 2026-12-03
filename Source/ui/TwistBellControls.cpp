#include "TwistBellControls.h"
#include "RubbishFonts.h"
#include "RubbishPalette.h"
#include "Parameters.h"
#include "TwistColours.h"

namespace rubbish
{
    TwistBellControls::TwistBellControls (juce::AudioProcessorValueTreeState& state, int bellIndex)
        : colour (getTwistBellColour (bellIndex)),
          freqKnob (state, getTwistBellIDs (bellIndex).freq, "Freq"),
          gainKnob (state, getTwistBellIDs (bellIndex).gain, "Gain"),
          qKnob (state, getTwistBellIDs (bellIndex).q, "Q"),
          moveKnob (state, getModAmountID (bellIndex, bellFreqTarget (bellIndex)), "Move"),
          lengthKnob (state, getLfoIDs (bellIndex).speedSync, "Rate"),
          speedKnob (state, getLfoIDs (bellIndex).speedFree, "Rate"),
          syncWatcher (*state.getParameter (getLfoIDs (bellIndex).sync), [this] (float value) { showSyncedRate (value >= 0.5f); })
    {
        nameLabel.setText ("Notch " + juce::String (bellIndex + 1), juce::dontSendNotification);
        nameLabel.setColour (juce::Label::textColourId, colour);
        nameLabel.setFont (fonts::marker (15.0f));
        addAndMakeVisible (nameLabel);

        for (auto* knob : { &freqKnob, &gainKnob, &qKnob, &moveKnob, &lengthKnob, &speedKnob })
            addAndMakeVisible (knob);

        moveKnob.showSweepFromCentre (colour);
        syncWatcher.sendInitialUpdate();
    }

    void TwistBellControls::showSyncedRate (bool synced)
    {
        lengthKnob.setVisible (synced);
        speedKnob.setVisible (! synced);
    }

    // A short bar in the notch's colour beside its name.
    void TwistBellControls::paint (juce::Graphics& g)
    {
        g.setColour (colour);
        g.fillRoundedRectangle (0.0f, 3.0f, 3.0f, static_cast<float> (nameHeight) - 6.0f, 1.5f);
    }

    void TwistBellControls::resized()
    {
        auto area = getLocalBounds();
        nameLabel.setBounds (area.removeFromTop (nameHeight).withTrimmedLeft (nameIndent - 4));

        LabelledKnob* knobs[] { &freqKnob, &gainKnob, &qKnob, &moveKnob, &lengthKnob };
        constexpr int totalShares = 3 * ringedColumnShare + 2 * plainColumnShare;
        const auto fullWidth = area.getWidth();

        for (size_t i = 0; i < std::size (knobs); ++i)
        {
            const auto share = i < 3 ? ringedColumnShare : plainColumnShare;
            const auto width = i == std::size (knobs) - 1 ? area.getWidth() : fullWidth * share / totalShares;
            knobs[i]->setBounds (area.removeFromLeft (width));
        }

        speedKnob.setBounds (lengthKnob.getBounds());
    }
}
