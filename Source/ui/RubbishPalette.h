#pragma once

#include <juce_graphics/juce_graphics.h>

/** The grimy / trashy look's colours (prd.md "Look"), in one place. */
namespace rubbish::palette
{
    inline const juce::Colour grime      { 0xff17160f }; // window background
    inline const juce::Colour panel      { 0xff22211b }; // worn metal panels
    inline const juce::Colour panelEdge  { 0xff3a382e };
    inline const juce::Colour tape       { 0xffd8cda4 }; // masking tape labels
    inline const juce::Colour ink        { 0xff16150f }; // marker pen on tape
    inline const juce::Colour chalk      { 0xffefe9d6 }; // main text, knob pointers
    inline const juce::Colour label      { 0xffbdb7a4 }; // small labels
    inline const juce::Colour dim        { 0xff8d8775 }; // hints
    inline const juce::Colour hazard     { 0xffe3d44a }; // stripe, LEDs, highlights
    inline const juce::Colour screen     { 0xff0b0c09 }; // display glass
    inline const juce::Colour screenEdge { 0xff33312a };
    inline const juce::Colour knobBody   { 0xff0e0e0b };
    inline const juce::Colour knobEdge   { 0xff4a473c };
    inline const juce::Colour knobShine  { 0xff1c1b16 };
    inline const juce::Colour knobScale  { 0xff3b392f };
    inline const juce::Colour knobGroove { 0xff2e2c25 };
    inline const juce::Colour switchFace { 0xff141410 };
    inline const juce::Colour ledOff     { 0xff3a3020 };
    inline const juce::Colour bypassed   { 0xff77746a };
}
