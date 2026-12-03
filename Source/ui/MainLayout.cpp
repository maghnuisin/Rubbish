#include "MainLayout.h"
#include "PanelStyle.h"
#include "Parameters.h"
#include "WindowDressing.h"

namespace rubbish
{
    MainLayout::MainLayout (juce::AudioProcessorValueTreeState& state,
                            LevelMeterSource& inputLevel,
                            LevelMeterSource& outputLevel,
                            TwistDisplaySource& twistPositions,
                            LfoShapeStore& lfoShapes,
                            LfoDisplaySource& lfoPositions,
                            LfoConnectionStore& lfoConnections)
        : twistPanel (state, twistPositions),
          bellsPanel (state),
          lfoSection (state, lfoShapes, lfoPositions, lfoConnections),
          inputMeter (inputLevel, "In"),
          drivePanel (state),
          swapButton (*state.getParameter (ParamIDs::filterOrder)),
          filtersPanel (state),
          outputPanel (state, outputLevel),
          filterOrderWatcher (*state.getParameter (ParamIDs::filterOrder),
                              [this] (float orderIndex) { showFilterOrder (orderIndex); })
    {
        for (auto* child : std::initializer_list<juce::Component*> { &twistPanel, &bellsPanel, &lfoSection, &inputMeter, &drivePanel, &swapButton,
                                                                     &filtersPanel, &outputPanel })
            addAndMakeVisible (child);

        filterOrderWatcher.sendInitialUpdate();
        enableLfoRingsOnKnobs (*this, lfoConnections);
    }

    // Every knob an LFO can move gets its rings, wherever it sits in the window.
    void MainLayout::enableLfoRingsOnKnobs (juce::Component& parent, LfoConnectionStore& connections)
    {
        for (auto* child : parent.getChildren())
        {
            if (auto* knob = dynamic_cast<LabelledKnob*> (child))
                knob->enableLfoRings (connections);
            else
                enableLfoRingsOnKnobs (*child, connections);
        }
    }

    void MainLayout::showFilterOrder (float orderIndex)
    {
        screamOrder = juce::roundToInt (orderIndex) == 1;
        resized();
    }

    void MainLayout::paint (juce::Graphics& g)
    {
        windowDressing::drawBackground (g, getLocalBounds());
        windowDressing::drawHeader (g, getLocalBounds().removeFromTop (headerHeight));
    }

    void MainLayout::resized()
    {
        auto area = getLocalBounds().withTrimmedTop (headerHeight).reduced (panelGap);
        layOutTopRow (area.removeFromTop (topRowHeight));
        area.removeFromTop (panelGap);
        bellsPanel.setBounds (area.removeFromTop (notchesHeight));
        area.removeFromTop (panelGap);
        layOutLowerPanels (area);
    }

    void MainLayout::layOutTopRow (juce::Rectangle<int> area)
    {
        lfoSection.setBounds (area.removeFromRight (LfoSection::preferredWidth));
        area.removeFromRight (panelGap);
        twistPanel.setBounds (area);
    }

    // In meter | first panel | swap | second panel | Output. Scream puts Filters first.
    void MainLayout::layOutLowerPanels (juce::Rectangle<int> area)
    {
        inputMeter.setBounds (area.removeFromLeft (LevelMeter::preferredWidth)
                                  .withTrimmedTop (panelStyle::titleHeight)
                                  .withTrimmedBottom (panelStyle::padding));
        area.removeFromLeft (panelGap);

        // Filters (5 knobs) and Output (4 knobs and its meter) share what is left so
        // that every knob column in both panels is the same width.
        const auto sharedWidth = area.getWidth() - DrivePanel::preferredWidth - FilterOrderSwapButton::preferredWidth
                                 - 3 * panelGap;
        const auto knobColumn = (sharedWidth - 2 * panelStyle::padding - OutputPanel::fixedWidth) / 9;
        const auto filtersWidth = 5 * knobColumn + 2 * panelStyle::padding;

        outputPanel.setBounds (area.removeFromRight (sharedWidth - filtersWidth));
        area.removeFromRight (panelGap);

        auto& firstPanel = screamOrder ? static_cast<juce::Component&> (filtersPanel) : drivePanel;
        auto& secondPanel = screamOrder ? static_cast<juce::Component&> (drivePanel) : filtersPanel;
        const auto firstWidth = screamOrder ? filtersWidth : DrivePanel::preferredWidth;

        firstPanel.setBounds (area.removeFromLeft (firstWidth));
        area.removeFromLeft (panelGap);
        swapButton.setBounds (area.removeFromLeft (FilterOrderSwapButton::preferredWidth)
                                  .withSizeKeepingCentre (FilterOrderSwapButton::preferredWidth,
                                                          FilterOrderSwapButton::preferredHeight));
        area.removeFromLeft (panelGap);
        secondPanel.setBounds (area);
    }
}
