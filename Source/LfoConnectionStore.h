#pragma once

#include "Parameters.h"

#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>

#include <array>
#include <bitset>

namespace rubbish
{
    /** Which knobs each LFO is connected to (the coloured rings). A ring at 0% is
        still connected (prd.md: each bell's Freq starts connected to its LFO at 0%),
        so this is remembered separately from the ring amounts. The audio side never
        needs it: a ring at 0% moves nothing.

        Message thread and project saving/loading only. Saved with the project. */
    class LfoConnectionStore final : public juce::ChangeBroadcaster
    {
    public:
        using Connections = std::array<std::bitset<numModTargets>, numLfos>;

        /** LFOs 1-3 start connected to their bell's Freq; LFO 4 to nothing. */
        static Connections makeDefaults();

        LfoConnectionStore();

        bool isConnected (int lfoIndex, int targetIndex) const;
        void connect (int lfoIndex, int targetIndex);
        void disconnect (int lfoIndex, int targetIndex);

        Connections getAll() const;
        void restoreAll (const Connections& connections);

        /** Saving inside the plugin's state: <LFO_CONNECTIONS lfo1="0 9" .../> (target indices). */
        static void writeInto (juce::ValueTree& state, const Connections& connections);

        /** Takes the connections out of a loaded state tree, or the defaults if the
            project was saved before they were remembered. */
        static Connections takeFrom (juce::ValueTree& state);

    private:
        void setConnected (int lfoIndex, int targetIndex, bool connected);

        juce::CriticalSection lock;
        Connections connections;
    };
}
