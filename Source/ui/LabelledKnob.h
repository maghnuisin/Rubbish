#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "FineDragSlider.h"
#include "LfoRings.h"
#include "RingedKnobLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

namespace rubbish
{
    /** A rotary knob with its name above and its value (with unit) below,
        attached to one parameter.

        Drag up/down to change it; hold Shift, Cmd or Ctrl for fine adjustment;
        double-click to reset; scroll to nudge; click the value to type one.

        Knobs an LFO can move also take LFOs dragged onto them and show their rings;
        right-clicking anywhere on them opens the LFO menu (Bypass / Remove). */
    class LabelledKnob final : public juce::Component,
                               public juce::DragAndDropTarget
    {
    public:
        /** displayName replaces the parameter's own name above the knob, if given. */
        LabelledKnob (juce::AudioProcessorValueTreeState& state, const juce::String& parameterId,
                      const juce::String& displayName = {});

        /** Small version for a row of controls under shared column names:
            no name above, value box to the right of the knob. */
        void useRowStyle();

        /** No name above the knob (for tables whose column names sit above the rows). */
        void hideName();

        /** Drive: a volume-style wedge around the knob (needs enableLfoRings' knob style). */
        void showVolumeWedge();

        /** Move: the knob's sweep from the centre, drawn in this colour. */
        void showSweepFromCentre (juce::Colour colour);

        /** Shows LFO rings and accepts dropped LFOs, if this knob is one an LFO can move. */
        void enableLfoRings (LfoConnectionStore& connections);

        void resized() override;
        void mouseDown (const juce::MouseEvent& event) override;

        bool isInterestedInDragSource (const SourceDetails& details) override;
        void itemDragEnter (const SourceDetails& details) override;
        void itemDragExit (const SourceDetails& details) override;
        void itemDropped (const SourceDetails& details) override;

        /** What an LFO drag handle carries: "lfo" plus its 0-based index. */
        static juce::var describeLfoDrag (int lfoIndex);

    private:
        static constexpr int nameHeight = 14;
        static constexpr int valueBoxHeight = 16;
        static constexpr int rowValueBoxWidth = 62;

        static int readDraggedLfo (const SourceDetails& details);
        juce::Rectangle<int> getCompactArea() const;
        void placeRings();

        bool rowStyle = false;
        bool nameHidden = false;
        juce::AudioProcessorValueTreeState& state;
        const juce::String parameterId;

        RingedKnobLookAndFeel ringedLook; // declared before the knob, so it outlives it
        juce::Label nameLabel;
        FineDragSlider knob;
        juce::AudioProcessorValueTreeState::SliderAttachment attachment;
        std::unique_ptr<LfoRings> rings; // after the knob, which it draws around
    };
}
