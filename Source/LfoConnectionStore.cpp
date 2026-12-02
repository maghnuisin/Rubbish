#include "LfoConnectionStore.h"

namespace rubbish
{
    namespace
    {
        const juce::Identifier connectionsType { "LFO_CONNECTIONS" };

        juce::Identifier lfoProperty (int lfoIndex)
        {
            return juce::Identifier ("lfo" + juce::String (lfoIndex + 1));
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

    LfoConnectionStore::LfoConnectionStore() : connections (makeDefaults()) {}

    bool LfoConnectionStore::isConnected (int lfoIndex, int targetIndex) const
    {
        const juce::ScopedLock sl (lock);
        return isValidPair (lfoIndex, targetIndex)
               && connections[static_cast<size_t> (lfoIndex)].test (static_cast<size_t> (targetIndex));
    }

    void LfoConnectionStore::connect (int lfoIndex, int targetIndex) { setConnected (lfoIndex, targetIndex, true); }
    void LfoConnectionStore::disconnect (int lfoIndex, int targetIndex) { setConnected (lfoIndex, targetIndex, false); }

    void LfoConnectionStore::setConnected (int lfoIndex, int targetIndex, bool connected)
    {
        jassert (isValidPair (lfoIndex, targetIndex));

        if (! isValidPair (lfoIndex, targetIndex))
            return;

        {
            const juce::ScopedLock sl (lock);
            connections[static_cast<size_t> (lfoIndex)].set (static_cast<size_t> (targetIndex), connected);
        }

        sendChangeMessage();
    }

    LfoConnectionStore::Connections LfoConnectionStore::getAll() const
    {
        const juce::ScopedLock sl (lock);
        return connections;
    }

    void LfoConnectionStore::restoreAll (const Connections& newConnections)
    {
        {
            const juce::ScopedLock sl (lock);
            connections = newConnections;
        }

        sendChangeMessage();
    }

    void LfoConnectionStore::writeInto (juce::ValueTree& state, const Connections& connections)
    {
        state.removeChild (state.getChildWithName (connectionsType), nullptr);
        juce::ValueTree tree (connectionsType);

        for (int lfo = 0; lfo < numLfos; ++lfo)
        {
            juce::StringArray targets;

            for (int target = 0; target < numModTargets; ++target)
                if (connections[static_cast<size_t> (lfo)].test (static_cast<size_t> (target)))
                    targets.add (juce::String (target));

            tree.setProperty (lfoProperty (lfo), targets.joinIntoString (" "), nullptr);
        }

        state.appendChild (tree, nullptr);
    }

    LfoConnectionStore::Connections LfoConnectionStore::takeFrom (juce::ValueTree& state)
    {
        const auto tree = state.getChildWithName (connectionsType);

        if (! tree.isValid())
            return makeDefaults();

        Connections connections {};

        for (int lfo = 0; lfo < numLfos; ++lfo)
            for (const auto& token : juce::StringArray::fromTokens (tree.getProperty (lfoProperty (lfo)).toString(), " ", {}))
                if (const auto target = token.getIntValue(); isValidPair (lfo, target))
                    connections[static_cast<size_t> (lfo)].set (static_cast<size_t> (target));

        state.removeChild (tree, nullptr);
        return connections;
    }
}
