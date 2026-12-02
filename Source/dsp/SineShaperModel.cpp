#include "SineShaperModel.h"

#include "ModelHelpers.h"

#include <cmath>

namespace rubbish
{
    void SineShaperModel::prepare (double) noexcept
    {
        setDrive ({});
        reset();
    }

    void SineShaperModel::reset() noexcept
    {
        previousPhase = 0.0;
    }

    // The signal already carries Drive's gain; this sets the extra (or reduced) gain into the sine.
    void SineShaperModel::setDrive (const DriveState& drive) noexcept
    {
        const auto foldDepthDb = foldDepthAtZeroDb + foldDepthRatio * drive.driveDb + foldDepthFromPushDb * drive.push;
        foldGain = modelHelpers::decibelsToGain (foldDepthDb - drive.totalDb);
    }

    // Average of sin() between the previous and current phase (exact integral of the curve
    // over the sample), which removes most of the fold's aliasing. Divided by foldGain so
    // quiet signals keep their level, like the other Characters.
    float SineShaperModel::process (float x) noexcept
    {
        const auto phase = static_cast<double> (foldGain) * x;
        const auto step = phase - previousPhase;
        const auto folded = std::abs (step) < 1.0e-6
                                ? std::sin (0.5 * (phase + previousPhase))
                                : (std::cos (previousPhase) - std::cos (phase)) / step;
        previousPhase = phase;
        return static_cast<float> (folded / foldGain);
    }
}
