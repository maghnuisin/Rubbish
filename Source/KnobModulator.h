#pragma once

#include "Parameters.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>

namespace rubbish
{
    /** The knobs outside Twist that an LFO can move (Drive through Output), plus Push.

        Once per short piece of audio it reads each knob, glides it (50 ms, so moving
        a knob never zips), adds the LFO rings' movement in "knob travel" (a ring at
        100% can push the knob across its whole range) and keeps the result inside the
        knob's own range. Works on the knob's 0..1 travel, so log-scaled knobs like the
        cutoffs move evenly. Audio thread only; nothing here allocates or locks. */
    class KnobModulator
    {
    public:
        explicit KnobModulator (juce::AudioProcessorValueTreeState& state);

        void prepare (double sampleRate);

        /** Jumps every glide to the knob's current setting. */
        void reset() noexcept;

        /** Call at the start of each piece: picks up any knob moves. */
        void readKnobs() noexcept;

        /** Call at the end of each piece: moves the glides on. */
        void advance (int numSamples) noexcept;

        /** The knob's value in its own units (dB, Hz, %), moved by the LFOs.
            movement is ModulationMatrix's output for this knob, or nullptr if none. */
        float valueOf (int targetIndex, const float* movement) const noexcept;

        /** Push, gliding between 0 (off) and 1 (on). */
        float getPush() const noexcept { return push.getCurrentValue(); }

        static constexpr int firstTarget = numTwistBells * 3; // the bells are moved inside TwistStage

    private:
        struct Knob
        {
            juce::RangedAudioParameter* parameter = nullptr;
            std::atomic<float>* rawValue = nullptr;
            juce::SmoothedValue<float> travel; // 0..1
        };

        static constexpr int numKnobs = numModTargets - firstTarget;
        static constexpr double glideSeconds = 0.05;

        std::array<Knob, numKnobs> knobs;
        std::atomic<float>* pushValue = nullptr;
        juce::SmoothedValue<float> push;
    };
}
