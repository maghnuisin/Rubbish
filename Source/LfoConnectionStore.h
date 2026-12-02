#pragma once

#include "Parameters.h"

#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>

#include <array>
#include <atomic>
#include <bitset>

namespace rubbish
{
    /** Which knobs each LFO is connected to (the coloured rings). A ring at 0% is
        still connected (prd.md: each bell's Freq starts connected to its LFO at 0%),
        so this is remembered separately from the ring amounts.

        Also remembers which rings are bypassed (switched off but keeping their
        amount). The audio side reads only that, through isBypassedForAudio().

        Everything else is message thread and project saving/loading only. Saved with the project. */
    class LfoConnectionStore final : public juce::ChangeBroadcaster
    {
    public:
        using Connections = std::array<std::bitset<numModTargets>, numLfos>;

        /** What's saved with a project. */
        struct Saved
        {
            Connections connected;
            Connections bypassed {};
        };

        /** LFOs 1-3 start connected to their bell's Freq; LFO 4 to nothing. */
        static Connections makeDefaults();

        LfoConnectionStore();

        bool isConnected (int lfoIndex, int targetIndex) const;
        void connect (int lfoIndex, int targetIndex);
        /** Also clears the ring's bypass. */
        void disconnect (int lfoIndex, int targetIndex);

        bool isBypassed (int lfoIndex, int targetIndex) const;
        void setBypassed (int lfoIndex, int targetIndex, bool bypassed);

        /** Audio thread: lock-free, never blocks. */
        bool isBypassedForAudio (int lfoIndex, int targetIndex) const noexcept;

        Saved getAll() const;
        void restoreAll (const Saved& saved);

        /** Saving inside the plugin's state:
            <LFO_CONNECTIONS lfo1="0 9" bypassed1="9" .../> (target indices). */
        static void writeInto (juce::ValueTree& state, const Saved& saved);

        /** Takes the connections out of a loaded state tree, or the defaults if the
            project was saved before they were remembered. Older projects have nothing bypassed. */
        static Saved takeFrom (juce::ValueTree& state);

    private:
        static_assert (numModTargets <= 32, "bypass bits for the audio thread fit in 32 bits");

        void setBit (Connections& bits, int lfoIndex, int targetIndex, bool value);
        void publishBypassForAudio();

        juce::CriticalSection lock;
        Saved current;
        std::array<std::atomic<juce::uint32>, numLfos> bypassedForAudio {};
    };
}
