#pragma once

#include "BellsPanel.h"
#include "DrivePanel.h"
#include "FilterOrderSwapButton.h"
#include "FiltersPanel.h"
#include "LevelMeter.h"
#include "LfoSection.h"
#include "OutputPanel.h"
#include "TwistPanel.h"
#include "WindowDressing.h"

namespace rubbish
{
    /** Everything in the window, laid out at one fixed design size:
        the RUBBISH header; Twist beside the tabbed LFO panel; the three notches
        side by side; then In meter | Drive | swap | Filters | Output (with Out meter).
        It is also where LFO handles are dragged from and onto knobs.
        The editor scales this whole component up or down as the window resizes,
        so text, knobs and spacing always keep their proportions. */
    class MainLayout final : public juce::Component,
                             public juce::DragAndDropContainer
    {
    public:
        MainLayout (juce::AudioProcessorValueTreeState& state,
                    LevelMeterSource& inputLevel,
                    LevelMeterSource& outputLevel,
                    TwistDisplaySource& twistPositions,
                    LfoShapeStore& lfoShapes,
                    LfoDisplaySource& lfoPositions,
                    LfoConnectionStore& lfoConnections);

        void paint (juce::Graphics& g) override;
        void resized() override;

        static constexpr int panelGap = 8;
        static constexpr int designWidth = 924;
        static constexpr int headerHeight = windowDressing::headerHeight + windowDressing::stripeHeight;
        static constexpr int topRowHeight = 220;
        static constexpr int notchesHeight = 140;
        static constexpr int lowerHeight = 180;
        static constexpr int designHeight = headerHeight + topRowHeight + notchesHeight + lowerHeight + 4 * panelGap;

    private:
        void showFilterOrder (float orderIndex);
        void layOutTopRow (juce::Rectangle<int> area);
        void layOutLowerPanels (juce::Rectangle<int> area);
        void enableLfoRingsOnKnobs (juce::Component& parent, LfoConnectionStore& connections);

        TwistPanel twistPanel;
        BellsPanel bellsPanel;
        LfoSection lfoSection;
        LevelMeter inputMeter;
        DrivePanel drivePanel;
        FilterOrderSwapButton swapButton;
        FiltersPanel filtersPanel;
        OutputPanel outputPanel;

        bool screamOrder = false;

        // Scream puts the filters before the distortion, so the panels swap places to show it.
        juce::ParameterAttachment filterOrderWatcher;
    };
}
