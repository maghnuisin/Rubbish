#pragma once

#include "KnobFollow.h"

#include "CharacterBank.h"

#include <juce_dsp/juce_dsp.h>

#include <vector>

namespace rubbish
{
    /** Runs the selected Character on every sample (at the oversampled rate). Each Character
        follows Drive and Push (Push makes it harder as well as hotter), and Drive and Push
        glide, so nothing zips. Changing Character crossfades from the old model to the new
        one over 30 ms, so nothing clicks. */
    class CharacterShaper
    {
    public:
        void prepare (double sampleRate, int numChannels);
        void reset();
        void setCharacter (Character newCharacter) noexcept;
        void setDrive (const DriveState& newDrive) noexcept;
        void process (juce::dsp::AudioBlock<float>& block) noexcept;

    private:
        void refreshDrive (int samplesToAdvance) noexcept;
        float shapeSample (CharacterBank& bank, float x, float fadeToCurrent) noexcept;

        static constexpr double crossfadeSeconds = 0.03;
        static constexpr double driveGlideSeconds = knobFollowSeconds; // matches the drive gain ramp
        static constexpr int samplesPerDriveUpdate = 16;

        Character current = Character::tape;
        Character previous = Character::tape;
        juce::SmoothedValue<float> crossfade { 1.0f };

        juce::SmoothedValue<float> driveDb, totalDb, push;
        int samplesUntilDriveUpdate = 0;

        std::vector<CharacterBank> banks; // one per channel
    };
}
