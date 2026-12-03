#include "LabelledKnob.h"
#include "Parameters.h"
#include "RubbishFonts.h"

namespace rubbish
{
    namespace
    {
        juce::RangedAudioParameter& getParameter (juce::AudioProcessorValueTreeState& state, const juce::String& id)
        {
            auto* parameter = state.getParameter (id);
            jassert (parameter != nullptr); // a parameter ID is missing from createParameterLayout()
            return *parameter;
        }

        double getDefaultValue (const juce::RangedAudioParameter& parameter)
        {
            return parameter.convertFrom0to1 (parameter.getDefaultValue());
        }
    }

    LabelledKnob::LabelledKnob (juce::AudioProcessorValueTreeState& stateToUse, const juce::String& id,
                                const juce::String& displayName)
        : state (stateToUse),
          parameterId (id),
          attachment (stateToUse, id, knob)
    {
        const auto& parameter = getParameter (state, parameterId);

        nameLabel.setText ((displayName.isNotEmpty() ? displayName : parameter.getName (64)).toUpperCase(), juce::dontSendNotification);
        nameLabel.setFont (fonts::mono (10.0f));
        nameLabel.setJustificationType (juce::Justification::centred);
        nameLabel.setMinimumHorizontalScale (0.6f); // squeeze long names rather than cut them off
        addAndMakeVisible (nameLabel);

        knob.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        knob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, valueBoxHeight);
        knob.setDoubleClickReturnValue (true, getDefaultValue (parameter));
        addAndMakeVisible (knob);
    }

    void LabelledKnob::useRowStyle()
    {
        rowStyle = true;
        nameLabel.setVisible (false);
        resized();
    }

    void LabelledKnob::hideName()
    {
        nameHidden = true;
        nameLabel.setVisible (false);
        resized();
    }

    void LabelledKnob::showVolumeWedge()
    {
        knob.getProperties().set (RingedKnobLookAndFeel::volumeWedgeProperty, true);
        resized();
    }

    void LabelledKnob::showSweepFromCentre (juce::Colour colour)
    {
        knob.getProperties().set (RubbishLookAndFeel::sweepColourProperty, static_cast<juce::int64> (colour.getARGB()));
        knob.repaint();
    }

    void LabelledKnob::enableLfoRings (LfoConnectionStore& connections)
    {
        const auto target = getModTargetIDs().indexOf (parameterId);

        if (target < 0)
            return; // switches, menus and LFO settings can't take an LFO

        knob.setLookAndFeel (&ringedLook);
        rings = std::make_unique<LfoRings> (state, connections, knob, target);
        addAndMakeVisible (*rings);

        // Right-clicking the knob, its value, its name or the space around it all open the LFO menu.
        knob.onRightClick = [this] { rings->showLfoMenu(); };
        nameLabel.setInterceptsMouseClicks (false, false);
        resized();
    }

    juce::var LabelledKnob::describeLfoDrag (int lfoIndex)
    {
        return "lfo" + juce::String (lfoIndex);
    }

    int LabelledKnob::readDraggedLfo (const SourceDetails& details)
    {
        const auto text = details.description.toString();

        if (! text.startsWith ("lfo"))
            return -1;

        const auto index = text.substring (3).getIntValue();
        return juce::isPositiveAndBelow (index, numLfos) ? index : -1;
    }

    bool LabelledKnob::isInterestedInDragSource (const SourceDetails& details)
    {
        return rings != nullptr && readDraggedLfo (details) >= 0;
    }

    void LabelledKnob::itemDragEnter (const SourceDetails&) { rings->setDropHighlight (true); }
    void LabelledKnob::itemDragExit (const SourceDetails&)  { rings->setDropHighlight (false); }

    void LabelledKnob::itemDropped (const SourceDetails& details)
    {
        rings->setDropHighlight (false);
        rings->connect (readDraggedLfo (details));
    }

    void LabelledKnob::mouseDown (const juce::MouseEvent& event)
    {
        if (rings != nullptr && event.mods.isPopupMenu())
            rings->showLfoMenu();
    }

    void LabelledKnob::resized()
    {
        if (rowStyle)
        {
            knob.setTextBoxStyle (juce::Slider::TextBoxRight, false, juce::jmin (rowValueBoxWidth, getWidth() / 2),
                                  valueBoxHeight);
            knob.setBounds (getLocalBounds());
            placeRings();
            return;
        }

        auto area = getCompactArea();
        if (! nameHidden)
            nameLabel.setBounds (area.removeFromTop (nameHeight));
        knob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::jmin (80, getWidth()), valueBoxHeight);
        knob.setBounds (area);
        placeRings();
    }

    // Name, knob and value kept together, centred in a space taller than the knob needs.
    juce::Rectangle<int> LabelledKnob::getCompactArea() const
    {
        const auto textHeight = (nameHidden ? 0 : nameHeight) + valueBoxHeight;
        const auto knobSize = juce::jmin (getWidth(), getHeight() - textHeight);
        return getLocalBounds().withSizeKeepingCentre (getWidth(), juce::jmax (0, knobSize) + textHeight);
    }

    void LabelledKnob::placeRings()
    {
        if (rings != nullptr)
            rings->setBounds (knob.getBounds());
    }
}
