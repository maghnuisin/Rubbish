#include "TwistPanel.h"
#include "PanelStyle.h"
#include "Parameters.h"

namespace rubbish
{
    TwistPanel::TwistPanel (juce::AudioProcessorValueTreeState& state, TwistDisplaySource& bellPositions)
        : display (state, bellPositions),
          twistAttachment (state, ParamIDs::twist, twistButton)
    {
        twistButton.setClickingTogglesState (true);
        twistButton.setTooltip ("Switch the three moving notches on or off");
        addAndMakeVisible (display);
        addAndMakeVisible (twistButton);
    }

    void TwistPanel::paint (juce::Graphics& g)
    {
        panelStyle::drawFrame (g, getLocalBounds(), "Twist");
    }

    // The toggle sits in the title row, just right of the TWIST tape.
    void TwistPanel::resized()
    {
        const auto tape = panelStyle::getTitleTapeArea (getLocalBounds(), "Twist");
        twistButton.setBounds (juce::roundToInt (tape.getRight()) + 14, juce::roundToInt (tape.getCentreY()) - toggleHeight / 2,
                               toggleWidth, toggleHeight);
        display.setBounds (panelStyle::getContentArea (getLocalBounds()));
    }
}
