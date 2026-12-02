#include "TapeModel.h"

#include <algorithm>
#include <cmath>

namespace rubbish
{
    namespace
    {
        double hardClip (double x) noexcept { return std::clamp (x, -1.0, 1.0); }

        double hardClipIntegral (double x) noexcept
        {
            const auto a = std::abs (x);
            return a <= 1.0 ? 0.5 * x * x : a - 0.5;
        }
    }

    void TapeModel::prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        outputLevel.prepare (bloomAttackSeconds, bloomReleaseSeconds, sampleRate);
        setDrive ({});
        reset();
    }

    void TapeModel::reset() noexcept
    {
        outputLevel.reset();
        topEnd.reset();
        lastOutput = 0.0f;
        previousInput = 0.0;
    }

    void TapeModel::setDrive (const DriveState& drive) noexcept
    {
        const auto fraction = driveFraction (drive);
        bloom = modelHelpers::lerp (0.2f, 0.35f, drive.push);
        hardKnee = 0.3f * drive.push;

        // 30 kHz (inaudible) with Drive at 0, down to about 9 kHz at full Drive.
        const auto cutoffHz = 30000.0f * std::pow (0.3f, fraction) * modelHelpers::lerp (1.0f, 0.8f, drive.push);
        topEnd.setCutoff (std::min (cutoffHz, static_cast<float> (0.45 * sampleRate)), sampleRate);
    }

    double TapeModel::antialiasedCurve (double x) noexcept
    {
        const auto soft = modelHelpers::antiderivativeAverage (x, previousInput, modelHelpers::logCosh,
                                                               [] (double v) { return std::tanh (v); });
        const auto hard = hardKnee > 0.0f
                              ? modelHelpers::antiderivativeAverage (x, previousInput, hardClipIntegral, hardClip)
                              : soft;
        previousInput = x;
        return soft + hardKnee * (hard - soft);
    }

    // The output is never above 1, so the bloom eases the drive back by at most about 3 dB.
    float TapeModel::process (float x) noexcept
    {
        const auto ease = 1.0f / (1.0f + bloom * outputLevel.process (lastOutput));
        lastOutput = topEnd.process (static_cast<float> (antialiasedCurve (static_cast<double> (x) * ease)));
        return lastOutput;
    }
}
