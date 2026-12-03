#include "OutputPanel.h"
#include "PanelStyle.h"
#include "Parameters.h"

namespace rubbish
{
    OutputPanel::OutputPanel (juce::AudioProcessorValueTreeState& state, LevelMeterSource& outputLevel)
        : dynamicsRestoreKnob (state, ParamIDs::dynamicsRestore, "Dyn. Restore"),
          spreadKnob (state, ParamIDs::spread),
          mixKnob (state, ParamIDs::mix),
          outputKnob (state, ParamIDs::output),
          meter (outputLevel, "Out"),
          autoGainAttachment (state, ParamIDs::autoGain, autoGainButton),
          deltaAttachment (state, ParamIDs::delta, deltaButton)
    {
        autoGainButton.setClickingTogglesState (true);
        deltaButton.setClickingTogglesState (true);

        for (auto* child : std::initializer_list<juce::Component*> { &dynamicsRestoreKnob, &spreadKnob, &mixKnob,
                                                                     &outputKnob, &autoGainButton, &deltaButton, &meter })
            addAndMakeVisible (child);
    }

    void OutputPanel::paint (juce::Graphics& g)
    {
        panelStyle::drawFrame (g, getLocalBounds(), "Output");
    }

    void OutputPanel::resized()
    {
        auto area = panelStyle::getContentArea (getLocalBounds());

        meter.setBounds (area.removeFromRight (LevelMeter::preferredWidth));
        area.removeFromRight (panelStyle::padding);

        layOutToggles (area.removeFromBottom (togglesHeight));
        area.removeFromBottom (4);
        layOutKnobs (area);
    }

    void OutputPanel::layOutKnobs (juce::Rectangle<int> area)
    {
        const auto knobWidth = area.getWidth() / 4;

        for (auto* knob : { &dynamicsRestoreKnob, &spreadKnob, &mixKnob })
            knob->setBounds (area.removeFromLeft (knobWidth));

        outputKnob.setBounds (area);
    }

    void OutputPanel::layOutToggles (juce::Rectangle<int> area)
    {
        const auto buttonWidth = juce::jmin (96, area.getWidth() / 2 - 4);
        area = area.withSizeKeepingCentre (2 * buttonWidth + 8, area.getHeight());
        autoGainButton.setBounds (area.removeFromLeft (buttonWidth));
        deltaButton.setBounds (area.removeFromRight (buttonWidth));
    }
}
