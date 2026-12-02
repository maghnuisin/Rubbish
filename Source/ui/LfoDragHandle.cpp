#include "LfoDragHandle.h"
#include "LabelledKnob.h"
#include "LfoColours.h"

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
        const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (colour);
        g.fillRoundedRectangle (bounds, 5.0f);

        g.setColour (juce::Colours::black.withAlpha (0.85f));
        g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
        g.drawText ("LFO " + juce::String (lfoIndex + 1), bounds.withTrimmedLeft (8.0f), juce::Justification::centredLeft);

        // Grip dots, to say "drag me".
        for (int i = 0; i < 3; ++i)
            g.fillEllipse (bounds.getRight() - 12.0f, bounds.getCentreY() - 5.0f + 4.0f * static_cast<float> (i), 2.5f, 2.5f);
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
