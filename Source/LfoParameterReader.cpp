#include "LfoParameterReader.h"
#include "Parameters.h"
#include "RawParameterLookup.h"

namespace rubbish
{
    namespace
    {
        constexpr float percentToFraction = 0.01f;
    }

    LfoParameterReader::LfoParameterReader (juce::AudioProcessorValueTreeState& state)
        : lfos { findLfoParameters (state, 0), findLfoParameters (state, 1), findLfoParameters (state, 2),
                 findLfoParameters (state, 3) },
          amounts { findAmounts (state, 0), findAmounts (state, 1), findAmounts (state, 2), findAmounts (state, 3) }
    {
        static_assert (LfoBank::numLfos == numLfos);
        static_assert (ModulationMatrix::numTargets == numModTargets);
    }

    LfoParameterReader::LfoParameters LfoParameterReader::findLfoParameters (juce::AudioProcessorValueTreeState& state,
                                                                             int lfoIndex)
    {
        const auto ids = getLfoIDs (lfoIndex);
        auto find = [&state] (const juce::String& id) { return &findRawParameter (state, id); };
        return { find (ids.mode), find (ids.sync), find (ids.speedSync), find (ids.speedFree),
                 find (ids.start), find (ids.smooth), find (ids.jitter), find (ids.offset), find (ids.unipolar) };
    }

    LfoParameterReader::AmountRow LfoParameterReader::findAmounts (juce::AudioProcessorValueTreeState& state, int lfoIndex)
    {
        AmountRow row {};

        for (int target = 0; target < numModTargets; ++target)
            row[static_cast<size_t> (target)] = &findRawParameter (state, getModAmountID (lfoIndex, target));

        return row;
    }

    LfoSettings LfoParameterReader::readLfo (int lfoIndex) const noexcept
    {
        const auto& p = lfos[static_cast<size_t> (juce::jlimit (0, LfoBank::numLfos - 1, lfoIndex))];
        LfoSettings settings;
        settings.modifiers.mode = p.mode->load() >= 0.5f ? LfoMode::random : LfoMode::draw;
        settings.modifiers.smooth = p.smooth->load() * percentToFraction;
        settings.modifiers.jitter = p.jitter->load() * percentToFraction;
        settings.modifiers.offset = p.offset->load() * percentToFraction;
        settings.modifiers.unipolar = p.unipolar->load() >= 0.5f;
        settings.synced = p.sync->load() >= 0.5f;
        settings.syncSpeedIndex = juce::roundToInt (p.speedSync->load());
        settings.freeSpeedHz = p.speedFree->load();
        settings.startCycles = p.start->load() / 360.0f; // degrees to fraction of a cycle
        return settings;
    }

    float LfoParameterReader::readAmount (int lfoIndex, int targetIndex) const noexcept
    {
        const auto lfo = static_cast<size_t> (juce::jlimit (0, LfoBank::numLfos - 1, lfoIndex));
        const auto target = static_cast<size_t> (juce::jlimit (0, ModulationMatrix::numTargets - 1, targetIndex));
        const auto percent = amounts[lfo][target]->load();
        return isRingAmountZero (percent) ? 0.0f : percent * percentToFraction; // lets unused rings cost nothing
    }
}
