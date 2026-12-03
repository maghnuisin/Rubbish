#include "LfoDragHandle.h"
#include "LabelledKnob.h"
#include "LfoColours.h"
#include "RubbishFonts.h"
#include "RubbishLookAndFeel.h"

namespace rubbish
{
    LfoDragHandle::LfoDragHandle (int index)
        : lfoIndex (index), colour (getLfoColour (index))
    {
        setTooltip ("Drag onto a knob to connect LFO " + juce::String (index + 1) + " to it");
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    }

    void LfoDragHandle::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat().reduced (0.5f, 1.0f).withTrimmedBottom (1.0f);
        RubbishLookAndFeel::drawSwitchFace (g, bounds, false, false, colour);

        paintGripDots (g, bounds.withWidth (20.0f));

        g.setColour (colour);
        g.setFont (fonts::marker (16.0f));
        g.drawText ("LFO " + juce::String (lfoIndex + 1), bounds.withTrimmedLeft (22.0f), juce::Justification::centredLeft);
    }

    // Two columns of three dots, to say "drag me".
    void LfoDragHandle::paintGripDots (juce::Graphics& g, juce::Rectangle<float> area) const
    {
        g.setColour (colour);

        for (int column = 0; column < 2; ++column)
            for (int row = 0; row < 3; ++row)
                g.fillEllipse (area.getCentreX() - 3.5f + 5.0f * static_cast<float> (column),
                               area.getCentreY() - 6.0f + 5.0f * static_cast<float> (row), 2.5f, 2.5f);
    }

    void LfoDragHandle::mouseDrag (const juce::MouseEvent& event)
    {
        if (event.getDistanceFromDragStart() < 4)
            return;

        if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor (this))
            if (! container->isDragAndDropActive())
                container->startDragging (LabelledKnob::describeLfoDrag (lfoIndex), this);
    }
}
