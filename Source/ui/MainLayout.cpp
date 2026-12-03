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
        twistPanel.setBounds (area.removeFromTop (twistHeight - panelGap));
        area.removeFromTop (panelGap);
        layOutMiddleRow (area.removeFromTop (middleHeight - panelGap));
        area.removeFromTop (panelGap);
        layOutLowerPanels (area);
    }

    void MainLayout::layOutMiddleRow (juce::Rectangle<int> area)
    {
        bellsPanel.setBounds (area.removeFromLeft (BellsPanel::preferredWidth));
        area.removeFromLeft (panelGap);
        lfoSection.setBounds (area);
    }

    // In meter | first panel | swap | second panel | Output. Scream puts Filters first.
    void MainLayout::layOutLowerPanels (juce::Rectangle<int> area)
    {
        inputMeter.setBounds (area.removeFromLeft (LevelMeter::preferredWidth)
                                  .withTrimmedTop (panelStyle::titleHeight)
                                  .withTrimmedBottom (panelStyle::padding));
        area.removeFromLeft (panelGap);

        outputPanel.setBounds (area.removeFromRight (OutputPanel::preferredWidth));
        area.removeFromRight (panelGap);

        auto& firstPanel = screamOrder ? static_cast<juce::Component&> (filtersPanel) : drivePanel;
        auto& secondPanel = screamOrder ? static_cast<juce::Component&> (drivePanel) : filtersPanel;
        const auto firstWidth = screamOrder ? FiltersPanel::preferredWidth : DrivePanel::preferredWidth;

        firstPanel.setBounds (area.removeFromLeft (firstWidth));
        area.removeFromLeft (panelGap);
        swapButton.setBounds (area.removeFromLeft (FilterOrderSwapButton::preferredWidth)
                                  .withSizeKeepingCentre (FilterOrderSwapButton::preferredWidth,
                                                          FilterOrderSwapButton::preferredHeight));
        area.removeFromLeft (panelGap);
        secondPanel.setBounds (area);
    }
}
