#include "RectifierModel.h"

#include "ModelHelpers.h"

#include <cmath>

namespace rubbish
{
    void RectifierModel::prepare (double sampleRate) noexcept
    {
        dcCoefficient = static_cast<float> (std::exp (-2.0 * 3.14159265358979 * dcCutoffHz / sampleRate));
        setDrive ({});
        reset();
    }

    void RectifierModel::reset() noexcept
    {
        previousInput = 0.0;
        dcPreviousIn = dcPreviousOut = 0.0f;
    }

    // The signal already carries Drive's gain; this sets the extra (or reduced) gain into the fuzz.
    void RectifierModel::setDrive (const DriveState& drive) noexcept
    {
        const auto depthDb = fuzzDepthAtZeroDb + fuzzDepthRatio * drive.driveDb + fuzzDepthFromPushDb * drive.push;
        fuzzGain = modelHelpers::decibelsToGain (depthDb - drive.totalDb);
        flipped = flippedAtZero + flippedFromDrive * driveFraction (drive) + flippedFromPush * drive.push;
    }

    // Divided by fuzzGain so quiet signals keep their level, like the other Characters.
    float RectifierModel::process (float x) noexcept
    {
        const auto fuzzed = shapeAveragedOverStep (static_cast<double> (fuzzGain) * x);
        return removeDc (static_cast<float> (fuzzed / fuzzGain));
    }

    double RectifierModel::shapeAveragedOverStep (double x) noexcept
    {
        const auto amount = static_cast<double> (flipped);
        const auto curve = [amount] (double u)
        {
            const auto t = std::tanh (u);
            return (1.0 - amount) * t + amount * std::abs (t);
        };
        const auto integral = [amount] (double u)
        {
            const auto l = modelHelpers::logCosh (u);
            return (1.0 - amount) * l + amount * (u < 0.0 ? -l : l);
        };

        const auto y = modelHelpers::antiderivativeAverage (x, previousInput, integral, curve);
        previousInput = x;
        return y;
    }

    // One-pole high-pass (DC blocker).
    float RectifierModel::removeDc (float x) noexcept
    {
        const auto y = dcCoefficient * (dcPreviousOut + x - dcPreviousIn);
        dcPreviousIn = x;
        dcPreviousOut = y;
        return y;
    }
}
