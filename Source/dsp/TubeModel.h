#pragma once

#include "Character.h"
#include "ModelHelpers.h"

namespace rubbish
{
    /** Tube: an off-centre tanh, so the two halves of the wave clip differently (even
        harmonics, "thick"). Like a real valve stage, it also clamps: when peaks drive the
        grid positive, grid current charges the coupling capacitor in proportion to the
        overshoot, shifting the whole wave down (Pakarinen & Yeh 2009; Aiken). So the first
        moment of a hit meets the resting curve, and a sustained loud note settles lower,
        clipping much harder on one side: thicker and more even-harmonic, at every Drive.
        The capacitor charges in about 10 ms and recovers in about 100 ms. The shift is
        always smaller than the peaks, so the sound never chokes to silence, and the moving
        centre point is subtracted so it doesn't thump.
        Push starts it more off-centre and clamps harder. The curve is antialiased with
        first-order antiderivative antialiasing. */
    class TubeModel
    {
    public:
        void prepare (double sampleRate) noexcept;
        void reset() noexcept;
        void setDrive (const DriveState& drive) noexcept;
        float process (float x) noexcept;

    private:
        static float smallSignalGain (float bias) noexcept;

        static constexpr double gridAttackSeconds = 0.01;
        static constexpr double gridReleaseSeconds = 0.1;
        static constexpr float gridThreshold = 1.0f;

        modelHelpers::EnvelopeFollower gridCurrent;
        float restingBias = 0.35f;
        float inputScale = 1.0f;   // 1 / slope at rest, so quiet signals keep their level
        float clamping = 0.5f;     // share of the peak overshoot the capacitor takes up
        double previousGridVoltage = 0.0;
    };
}
