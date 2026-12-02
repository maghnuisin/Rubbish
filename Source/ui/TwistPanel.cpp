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
        twistButton.setTooltip ("Switch the three moving bells on or off");
        addAndMakeVisible (display);
        addAndMakeVisible (twistButton);
    }

    void TwistPanel::paint (juce::Graphics& g)
    {
        panelStyle::drawFrame (g, getLocalBounds(), "Twist");
    }

    // The toggle sits in the title row, top left.
    void TwistPanel::resized()
    {
        const auto titleRow = getLocalBounds().removeFromTop (panelStyle::titleHeight).reduced (panelStyle::padding, 0);
        twistButton.setBounds (titleRow.withWidth (toggleWidth).withSizeKeepingCentre (toggleWidth, toggleHeight)
                                   .withX (titleRow.getX()).withY (titleRow.getCentreY() - toggleHeight / 2 + 3));
        display.setBounds (panelStyle::getContentArea (getLocalBounds()));
    }
}
