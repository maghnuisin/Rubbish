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
        setTooltip ("Click to show LFO " + juce::String (index + 1) + ". Drag onto a knob to connect it");
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        setRepaintsOnMouseActivity (true);
    }

    void LfoDragHandle::setSelected (bool shouldBeSelected)
    {
        if (selected == shouldBeSelected)
            return;

        selected = shouldBeSelected;
        repaint();
    }

    void LfoDragHandle::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat().reduced (0.5f, 1.0f).withTrimmedBottom (1.0f);
        const auto textColour = selected ? colour : colour.withMultipliedAlpha (0.5f);
        RubbishLookAndFeel::drawSwitchFace (g, bounds, isMouseOver(), false, textColour);

        if (selected)
        {
            g.setColour (colour.withAlpha (0.18f));
            g.fillRoundedRectangle (bounds, 3.0f);
        }

        paintGripDots (g, bounds.withWidth (16.0f), textColour);

        g.setColour (textColour);
        g.setFont (fonts::marker (14.0f));
        g.drawText ("LFO " + juce::String (lfoIndex + 1), bounds.withTrimmedLeft (17.0f), juce::Justification::centredLeft);
    }

    // Two columns of three dots, to say "drag me".
    void LfoDragHandle::paintGripDots (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour dotColour) const
    {
        g.setColour (dotColour);

        for (int column = 0; column < 2; ++column)
            for (int row = 0; row < 3; ++row)
                g.fillEllipse (area.getCentreX() - 3.0f + 4.0f * static_cast<float> (column),
                               area.getCentreY() - 5.0f + 4.0f * static_cast<float> (row), 2.0f, 2.0f);
    }

    void LfoDragHandle::mouseDrag (const juce::MouseEvent& event)
    {
        if (event.getDistanceFromDragStart() < dragThreshold)
            return;

        if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor (this))
            if (! container->isDragAndDropActive())
                container->startDragging (LabelledKnob::describeLfoDrag (lfoIndex), this);
    }

    void LfoDragHandle::mouseUp (const juce::MouseEvent& event)
    {
        if (! event.mouseWasDraggedSinceMouseDown() && onSelect != nullptr)
            onSelect();
    }
}
