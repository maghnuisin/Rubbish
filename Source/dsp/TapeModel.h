#pragma once

#include "Character.h"
#include "ModelHelpers.h"

namespace rubbish
{
    /** Tape: the warm tanh curve, plus two things real tape does that a fixed curve can't.
        - Bloom: loud, sustained passages ease the drive back slightly (an envelope of the
          output, tens of ms), so it squashes and breathes rather than just clipping.
        - Self-erasure: the harder it is driven, the more the top end softens.
        Push blends in a harder knee and darkens it further. The curve is antialiased with
        first-order antiderivative antialiasing on top of the stage's oversampling. */
    class TapeModel
    {
    public:
        void prepare (double sampleRate) noexcept;
        void reset() noexcept;
        void setDrive (const DriveState& drive) noexcept;
        float process (float x) noexcept;

    private:
        double antialiasedCurve (double x) noexcept;

        static constexpr double bloomAttackSeconds = 0.005;
        static constexpr double bloomReleaseSeconds = 0.15;

        double sampleRate = 48000.0;
        modelHelpers::EnvelopeFollower outputLevel;
        modelHelpers::OnePoleLowPass topEnd;
        float bloom = 0.0f;      // how far a full-level output eases the drive back
        float hardKnee = 0.0f;   // share of hard clip blended into the tanh
        float lastOutput = 0.0f;
        double previousInput = 0.0;
    };
}
