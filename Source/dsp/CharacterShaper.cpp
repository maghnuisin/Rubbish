#include "CharacterShaper.h"

namespace rubbish
{
    void CharacterShaper::prepare (double sampleRate, int numChannels)
    {
        jassert (sampleRate > 0.0 && numChannels > 0);
        crossfade.reset (sampleRate, crossfadeSeconds);

        for (auto* smoother : { &driveDb, &totalDb, &push })
            smoother->reset (sampleRate, driveGlideSeconds);

        banks.resize (static_cast<size_t> (numChannels));
        for (auto& bank : banks)
            bank.prepare (sampleRate);

        reset();
    }

    void CharacterShaper::reset()
    {
        previous = current;
        crossfade.setCurrentAndTargetValue (1.0f);

        for (auto* smoother : { &driveDb, &totalDb, &push })
            smoother->setCurrentAndTargetValue (smoother->getTargetValue());

        for (auto& bank : banks)
            bank.reset();

        refreshDrive (0);
        samplesUntilDriveUpdate = samplesPerDriveUpdate;
    }

    // The incoming model starts from rest, so it never carries stale memory from the last
    // time it was used.
    void CharacterShaper::setCharacter (Character newCharacter) noexcept
    {
        if (newCharacter == current)
            return;

        previous = current;
        current = newCharacter;
        crossfade.setCurrentAndTargetValue (0.0f);
        crossfade.setTargetValue (1.0f);

        for (auto& bank : banks)
            bank.reset (current);

        refreshDrive (0);
    }

    void CharacterShaper::setDrive (const DriveState& newDrive) noexcept
    {
        driveDb.setTargetValue (newDrive.driveDb);
        totalDb.setTargetValue (newDrive.totalDb);
        push.setTargetValue (newDrive.push);
    }

    // Updating the models' settings every few samples (rather than every sample) keeps the
    // cost low; the glide is far slower than the update rate, so it's inaudible.
    void CharacterShaper::refreshDrive (int samplesToAdvance) noexcept
    {
        // skip (0) would jump straight to the target, so read the current value instead.
        const auto advance = [samplesToAdvance] (juce::SmoothedValue<float>& value)
        {
            return samplesToAdvance > 0 ? value.skip (samplesToAdvance) : value.getCurrentValue();
        };

        const DriveState drive { advance (driveDb), advance (totalDb), advance (push) };

        for (auto& bank : banks)
        {
            bank.setDrive (current, drive);
            bank.setDrive (previous, drive);
        }
    }

    void CharacterShaper::process (juce::dsp::AudioBlock<float>& block) noexcept
    {
        const auto numChannels = juce::jmin (block.getNumChannels(), banks.size());
        const auto numSamples = block.getNumSamples();

        for (size_t i = 0; i < numSamples; ++i)
        {
            if (--samplesUntilDriveUpdate <= 0)
            {
                refreshDrive (samplesPerDriveUpdate);
                samplesUntilDriveUpdate = samplesPerDriveUpdate;
            }

            const auto fade = crossfade.getNextValue();

            for (size_t ch = 0; ch < numChannels; ++ch)
            {
                auto* data = block.getChannelPointer (ch);
                data[i] = shapeSample (banks[ch], data[i], fade);
            }
        }
    }

    float CharacterShaper::shapeSample (CharacterBank& bank, float x, float fadeToCurrent) noexcept
    {
        const auto currentOut = bank.process (current, x);

        if (fadeToCurrent >= 1.0f || previous == current)
            return currentOut;

        const auto previousOut = bank.process (previous, x);
        return previousOut + fadeToCurrent * (currentOut - previousOut);
    }
}
