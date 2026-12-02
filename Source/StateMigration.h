#pragma once

#include "LfoShapeStore.h"

#include <juce_data_structures/juce_data_structures.h>

#include <optional>

namespace rubbish
{
    /** Opens projects saved with version 2 so they sound the same in version 3:
        each bell's Move becomes the ring amount from its LFO onto its Freq, and its
        Shape, Speed and Start move into the matching LFO (the shared Sync is copied
        to LFOs 1-3). Does nothing to version 1 or version 3 state.
        Run before upgradeLegacyLfoShapes(), which finishes the job. */
    void upgradeVersion2State (juce::ValueTree& state);

    /** Projects saved before drawn LFO shapes had a Shape menu and Curve knob per LFO.
        Turns them into drawings that move the same way (Random wander becomes Random
        mode) and removes the old settings. Returns nothing if there was nothing to convert. */
    std::optional<LfoDrawings> upgradeLegacyLfoShapes (juce::ValueTree& state);

    /** Moves projects saved with an older Character list onto the current one
        (Tape / Console / Tube / Sine Shaper / Diode). From versions 1-2: Synth becomes Diode.
        From the Decapitator-study list: Heavy and Grit become Tube, Edge becomes Console.
        Does nothing to projects saved with the current list. */
    void upgradeCharacterChoices (juce::ValueTree& state);

    /** Tags the plugin's state as using the new Character list, so it is saved with it. */
    void markCurrentCharacterChoices (juce::ValueTree& state);
}
