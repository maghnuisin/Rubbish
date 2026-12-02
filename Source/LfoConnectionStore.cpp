#include "LfoConnectionStore.h"

namespace rubbish
{
    namespace
    {
        const juce::Identifier connectionsType { "LFO_CONNECTIONS" };

        juce::Identifier connectedProperty (int lfoIndex)
        {
            return juce::Identifier ("lfo" + juce::String (lfoIndex + 1));
        }

        juce::Identifier bypassedProperty (int lfoIndex)
        {
            return juce::Identifier ("bypassed" + juce::String (lfoIndex + 1));
        }

        using TargetBits = std::bitset<numModTargets>;

        juce::String listTargets (const TargetBits& bits)
        {
            juce::StringArray targets;

            for (size_t target = 0; target < bits.size(); ++target)
                if (bits.test (target))
                    targets.add (juce::String (static_cast<int> (target)));

            return targets.joinIntoString (" ");
        }

        TargetBits readTargets (const juce::String& text)
        {
            TargetBits bits;

            for (const auto& token : juce::StringArray::fromTokens (text, " ", {}))
                if (const auto target = token.getIntValue(); juce::isPositiveAndBelow (target, numModTargets))
                    bits.set (static_cast<size_t> (target));

            return bits;
        }

        bool isValidPair (int lfoIndex, int targetIndex)
        {
            return juce::isPositiveAndBelow (lfoIndex, numLfos) && juce::isPositiveAndBelow (targetIndex, numModTargets);
        }
    }

    LfoConnectionStore::Connections LfoConnectionStore::makeDefaults()
    {
        Connections defaults {};

        for (int bell = 0; bell < numTwistBells; ++bell)
            defaults[static_cast<size_t> (bell)].set (static_cast<size_t> (bellFreqTarget (bell)));

        return defaults;
    }

    LfoConnectionStore::LfoConnectionStore() : current { makeDefaults(), {} } {}

    bool LfoConnectionStore::isConnected (int lfoIndex, int targetIndex) const
    {
        const juce::ScopedLock sl (lock);
        return isValidPair (lfoIndex, targetIndex)
               && current.connected[static_cast<size_t> (lfoIndex)].test (static_cast<size_t> (targetIndex));
    }

    bool LfoConnectionStore::isBypassed (int lfoIndex, int targetIndex) const
    {
        const juce::ScopedLock sl (lock);
        return isValidPair (lfoIndex, targetIndex)
               && current.bypassed[static_cast<size_t> (lfoIndex)].test (static_cast<size_t> (targetIndex));
    }

    bool LfoConnectionStore::isBypassedForAudio (int lfoIndex, int targetIndex) const noexcept
    {
        return isValidPair (lfoIndex, targetIndex)
               && (bypassedForAudio[static_cast<size_t> (lfoIndex)].load (std::memory_order_relaxed)
                   & (1u << static_cast<unsigned> (targetIndex))) != 0;
    }

    void LfoConnectionStore::connect (int lfoIndex, int targetIndex)
    {
        setBit (current.connected, lfoIndex, targetIndex, true);
    }

    void LfoConnectionStore::disconnect (int lfoIndex, int targetIndex)
    {
        setBit (current.bypassed, lfoIndex, targetIndex, false);
        setBit (current.connected, lfoIndex, targetIndex, false);
    }

    void LfoConnectionStore::setBypassed (int lfoIndex, int targetIndex, bool bypassed)
    {
        setBit (current.bypassed, lfoIndex, targetIndex, bypassed);
    }

    void LfoConnectionStore::setBit (Connections& bits, int lfoIndex, int targetIndex, bool value)
    {
        jassert (isValidPair (lfoIndex, targetIndex));

        if (! isValidPair (lfoIndex, targetIndex))
            return;

        {
            const juce::ScopedLock sl (lock);
            bits[static_cast<size_t> (lfoIndex)].set (static_cast<size_t> (targetIndex), value);
            publishBypassForAudio();
        }

        sendChangeMessage();
    }

    void LfoConnectionStore::publishBypassForAudio()
    {
        for (size_t lfo = 0; lfo < static_cast<size_t> (numLfos); ++lfo)
            bypassedForAudio[lfo].store (static_cast<juce::uint32> (current.bypassed[lfo].to_ulong()),
                                         std::memory_order_relaxed);
    }

    LfoConnectionStore::Saved LfoConnectionStore::getAll() const
    {
        const juce::ScopedLock sl (lock);
        return current;
    }

    void LfoConnectionStore::restoreAll (const Saved& saved)
    {
        {
            const juce::ScopedLock sl (lock);
            current = saved;
            publishBypassForAudio();
        }

        sendChangeMessage();
    }

    void LfoConnectionStore::writeInto (juce::ValueTree& state, const Saved& saved)
    {
        state.removeChild (state.getChildWithName (connectionsType), nullptr);
        juce::ValueTree tree (connectionsType);

        for (int lfo = 0; lfo < numLfos; ++lfo)
        {
            tree.setProperty (connectedProperty (lfo), listTargets (saved.connected[static_cast<size_t> (lfo)]), nullptr);
            tree.setProperty (bypassedProperty (lfo), listTargets (saved.bypassed[static_cast<size_t> (lfo)]), nullptr);
        }

        state.appendChild (tree, nullptr);
    }

    LfoConnectionStore::Saved LfoConnectionStore::takeFrom (juce::ValueTree& state)
    {
        const auto tree = state.getChildWithName (connectionsType);

        if (! tree.isValid())
            return { makeDefaults(), {} };

        Saved saved {};

        for (int lfo = 0; lfo < numLfos; ++lfo)
        {
            saved.connected[static_cast<size_t> (lfo)] = readTargets (tree.getProperty (connectedProperty (lfo)).toString());
            saved.bypassed[static_cast<size_t> (lfo)] = readTargets (tree.getProperty (bypassedProperty (lfo)).toString());
        }

        state.removeChild (tree, nullptr);
        return saved;
    }
}
