#pragma once

#include "Character.h"

namespace rubbish
{
    /** Rectifier (octave-up fuzz): a tanh fuzz, part of which is flipped up (full-wave
        rectified). Flipping doubles the pitch, so a ringing octave above the note grows
        with Drive: faint at Drive 1, almost as loud as the note at 10. Push drives it
        harder and flips more of it.
        Antialiasing: first-order antiderivative averaging. The integral of tanh is
        log-cosh and of |tanh| it is sign(x)*log-cosh, so the blend has an exact integral.
        Flipping makes DC that follows the playing level, so a 30 Hz high-pass inside the
        model removes it before it can thump. */
    class RectifierModel
    {
    public:
        void prepare (double sampleRate) noexcept;
        void reset() noexcept;
        void setDrive (const DriveState& drive) noexcept;
        float process (float x) noexcept;

    private:
        double shapeAveragedOverStep (double x) noexcept;
        float removeDc (float x) noexcept;

        // Drive's 36 dB maps onto 6..36 dB of fuzz depth: the range chosen on the test bench.
        static constexpr float fuzzDepthAtZeroDb = 6.0f;
        static constexpr float fuzzDepthRatio = 30.0f / 36.0f;
        static constexpr float fuzzDepthFromPushDb = 10.0f;
        static constexpr float flippedAtZero = 0.25f;
        static constexpr float flippedFromDrive = 0.6f;
        static constexpr float flippedFromPush = 0.1f;
        static constexpr float dcCutoffHz = 30.0f;

        float fuzzGain = 1.0f;
        float flipped = flippedAtZero;
        float dcCoefficient = 0.0f;
        double previousInput = 0.0;
        float dcPreviousIn = 0.0f, dcPreviousOut = 0.0f;
    };
}
