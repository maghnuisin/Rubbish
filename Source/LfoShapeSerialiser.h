#pragma once

#include "LfoShapeStore.h"

#include <juce_data_structures/juce_data_structures.h>

#include <optional>

namespace rubbish
{
    /** Saving drawn LFO shapes inside the plugin's state, as one child of the
        state tree:  <LFO_SHAPES> <LFO> <POINT x y bend/> ... </LFO> ... </LFO_SHAPES> */
    namespace lfoShapeSerialiser
    {
        /** Adds (or replaces) the drawings in a state tree that is about to be saved. */
        void writeInto (juce::ValueTree& state, const LfoDrawings& drawings);

        /** Takes the drawings out of a loaded state tree (removing them from it), or
            nothing if the project was saved before drawn shapes existed. */
        std::optional<LfoDrawings> takeFrom (juce::ValueTree& state);

        /** One drawing as a tree (also used to build drawings during project upgrades). */
        juce::ValueTree toTree (const LfoShape& shape);
    }
}
