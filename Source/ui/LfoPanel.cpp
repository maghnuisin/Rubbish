#include "LfoPanel.h"
#include "RubbishFonts.h"
#include "RubbishPalette.h"
#include "LfoColours.h"
#include "PanelStyle.h"
#include "Parameters.h"

namespace rubbish
{
    namespace
    {
        // A menu needs its items before its attachment connects it. Item IDs start at 1.
        juce::ComboBox& withItems (juce::ComboBox& menu, const juce::StringArray& items)
        {
            menu.addItemList (items, 1);
            return menu;
        }

        juce::String getTargetName (int targetIndex)
        {
            static const juce::StringArray names { "Notch 1 Freq", "Notch 1 Gain", "Notch 1 Q",
                                                   "Notch 2 Freq", "Notch 2 Gain", "Notch 2 Q",
                                                   "Notch 3 Freq", "Notch 3 Gain", "Notch 3 Q",
                                                   "Drive", "Clean Low", "Low Cut", "Low Peak", "High Cut", "High Peak",
                                                   "Filter Follow", "Dyn. Restore", "Spread", "Mix", "Output" };
            return names[targetIndex];
        }
    }

    LfoPanel::LfoPanel (juce::AudioProcessorValueTreeState& stateToUse, LfoShapeStore& shapeStore,
                        LfoDisplaySource& positions, LfoConnectionStore& connectionStore, int index)
        : state (stateToUse),
          shapes (shapeStore),
          connections (connectionStore),
          lfoIndex (index),
          display (stateToUse, shapeStore, positions, index),
          lengthKnob (stateToUse, getLfoIDs (index).speedSync, "Length"),
          speedKnob (stateToUse, getLfoIDs (index).speedFree, "Speed"),
          startKnob (stateToUse, getLfoIDs (index).start, "Start"),
          smoothKnob (stateToUse, getLfoIDs (index).smooth, "Smooth"),
          jitterKnob (stateToUse, getLfoIDs (index).jitter, "Jitter"),
          offsetKnob (stateToUse, getLfoIDs (index).offset, "Offset"),
          modeAttachment (stateToUse, getLfoIDs (index).mode, withItems (modeMenu, lfoModeNames)),
          gridAttachment (stateToUse, getLfoIDs (index).grid, withItems (gridMenu, lfoGridNames)),
          syncAttachment (stateToUse, getLfoIDs (index).sync, syncButton),
          unipolarAttachment (stateToUse, getLfoIDs (index).unipolar, unipolarButton),
          syncWatcher (*stateToUse.getParameter (getLfoIDs (index).sync), [this] (float value) { showSyncedLength (value >= 0.5f); })
    {
        for (auto* child : std::initializer_list<juce::Component*> { &undoButton, &display, &modeMenu, &shapeButton,
                                                                     &gridMenu, &syncButton, &unipolarButton, &lengthKnob,
                                                                     &speedKnob, &startKnob, &smoothKnob, &jitterKnob,
                                                                     &offsetKnob, &connectionsLabel })
            addAndMakeVisible (child);

        configureButtons();
        shapes.addChangeListener (this);
        connections.addChangeListener (this);
        syncWatcher.sendInitialUpdate();
        refreshUndoButton();
        refreshConnectionsText();
        startTimerHz (4); // ring amounts can change from automation, so the connections line keeps up
    }

    LfoPanel::~LfoPanel()
    {
        shapes.removeChangeListener (this);
        connections.removeChangeListener (this);
    }

    void LfoPanel::configureButtons()
    {
        undoButton.setTooltip ("Undo the last change to this drawing");
        undoButton.onClick = [this] { shapes.undo (lfoIndex); };

        shapeButton.setTooltip ("Load a starting shape onto the display (Undo brings your drawing back)");
        shapeButton.onClick = [this] { showStartingShapeMenu(); };

        modeMenu.setTooltip ("Draw: plays the shape on the display. Random: a smooth random wander");
        gridMenu.setTooltip ("Snap points to this many steps across the display (hold Shift to ignore)");
        gridMenu.setTextWhenNothingSelected ("Grid");

        unipolarButton.setTooltip ("Unipolar: the LFO only moves the knob one way from where it is set");

        for (auto* toggle : { &syncButton, &unipolarButton })
            toggle->setClickingTogglesState (true);

        connectionsLabel.setFont (fonts::mono (9.0f));
        connectionsLabel.setColour (juce::Label::textColourId, palette::dim);
        connectionsLabel.setMinimumHorizontalScale (0.7f);
    }

    void LfoPanel::showStartingShapeMenu()
    {
        juce::PopupMenu menu;

        for (int i = 0; i < lfoStartingShapeNames.size(); ++i)
            menu.addItem (lfoStartingShapeNames[i], [this, i] { shapes.loadStartingShape (lfoIndex, static_cast<LfoStartingShape> (i)); });

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&shapeButton));
    }

    void LfoPanel::showSyncedLength (bool synced)
    {
        lengthKnob.setVisible (synced);
        speedKnob.setVisible (! synced);
        display.repaint(); // beat lines only show with Sync on
    }

    void LfoPanel::changeListenerCallback (juce::ChangeBroadcaster*)
    {
        refreshUndoButton();
        refreshConnectionsText();
    }

    void LfoPanel::timerCallback()
    {
        refreshConnectionsText();
    }

    void LfoPanel::refreshUndoButton()
    {
        undoButton.setEnabled (shapes.canUndo (lfoIndex));
    }

    // "→ Bell 1 Freq, Drive": every knob with this LFO's ring on it.
    void LfoPanel::refreshConnectionsText()
    {
        juce::StringArray names;

        for (int target = 0; target < numModTargets; ++target)
        {
            const auto* amount = state.getRawParameterValue (getModAmountID (lfoIndex, target));
            const auto moving = amount != nullptr && ! isRingAmountZero (amount->load());

            if (moving || connections.isConnected (lfoIndex, target))
                names.add (getTargetName (target) + (connections.isBypassed (lfoIndex, target) ? " (bypassed)" : ""));
        }

        const auto text = names.isEmpty() ? juce::String ("Not connected: drag the LFO tab onto a knob")
                                          : juce::String::fromUTF8 ("\xe2\x86\x92 ") + names.joinIntoString (", ");

        if (text != connectionsLabel.getText())
        {
            connectionsLabel.setText (text, juce::dontSendNotification);
            connectionsLabel.setTooltip (text);
        }
    }

    void LfoPanel::resized()
    {
        auto area = getLocalBounds();

        undoButton.setBounds (area.removeFromTop (tabRowHeight).removeFromRight (undoWidth));
        area.removeFromTop (gap);

        connectionsLabel.setBounds (area.removeFromBottom (connectionsHeight));
        layOutKnobRow (area.removeFromBottom (knobRowHeight));
        area.removeFromBottom (gap);
        layOutButtonRow (area.removeFromBottom (buttonRowHeight));
        area.removeFromBottom (gap);
        display.setBounds (area);
    }

    // One row: Mode | Shape | Grid | Sync | Unipolar, equal widths.
    void LfoPanel::layOutButtonRow (juce::Rectangle<int> area)
    {
        juce::Component* buttons[] { &modeMenu, &shapeButton, &gridMenu, &syncButton, &unipolarButton };
        constexpr int buttonGap = 4;
        const auto count = static_cast<int> (std::size (buttons));
        const auto width = (area.getWidth() - buttonGap * (count - 1)) / count;

        for (auto* button : buttons)
        {
            button->setBounds (area.removeFromLeft (width));
            area.removeFromLeft (buttonGap);
        }
    }

    void LfoPanel::layOutKnobRow (juce::Rectangle<int> area)
    {
        LabelledKnob* knobs[] { &lengthKnob, &startKnob, &smoothKnob, &jitterKnob, &offsetKnob };
        const auto width = area.getWidth() / static_cast<int> (std::size (knobs));

        for (auto* knob : knobs)
            knob->setBounds (area.removeFromLeft (width));

        speedKnob.setBounds (lengthKnob.getBounds());
    }
}
