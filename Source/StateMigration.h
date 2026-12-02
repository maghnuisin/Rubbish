#pragma once

#include <juce_data_structures/juce_data_structures.h>

namespace rubbish
{
    /** Opens projects saved with version 2 so they sound the same in version 3:
        each bell's Move becomes the ring amount from its LFO onto its Freq, and its
        Shape, Speed and Start move into the matching LFO (the shared Sync is copied
        to all three). Does nothing to version 1 or version 3 state. */
    void upgradeVersion2State (juce::ValueTree& state);

    /** Moves projects saved with an older Character list onto the current one
        (Tape / Console / Tube / Sine Shaper / Diode). From versions 1-2: Synth becomes Diode.
        From the Decapitator-study list: Heavy and Grit become Tube, Edge becomes Console.
        Does nothing to projects saved with the current list. */
    void upgradeCharacterChoices (juce::ValueTree& state);

    /** Tags the plugin's state as using the new Character list, so it is saved with it. */
    void markCurrentCharacterChoices (juce::ValueTree& state);
}
