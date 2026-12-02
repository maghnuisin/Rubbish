#include "ConsoleModel.h"

#include <cmath>

namespace rubbish
{
    void ConsoleModel::prepare (double sampleRate) noexcept
    {
        lowBand.setCutoff (transformerCornerHz, sampleRate);
        reset();
    }

    void ConsoleModel::reset() noexcept
    {
        lowBand.reset();
        previousInput = 0.0;
    }

    void ConsoleModel::setDrive (const DriveState& drive) noexcept
    {
        kneeEnd = modelHelpers::lerp (1.5f, 1.2f, drive.push);
        transformerAmount = modelHelpers::lerp (0.4f, 0.6f, drive.push);
    }

    // Unity gain for small signals; the slight offset makes the core saturate a little
    // sooner on one side, as real iron does. The DC this leaves is removed after the stage.
    float ConsoleModel::transformer (float low) const noexcept
    {
        static const float centre = std::tanh (coreAsymmetry);
        static const float slope = coreSaturation * (1.0f - centre * centre);
        return (std::tanh (coreSaturation * low + coreAsymmetry) - centre) / slope;
    }

    // Straight line through the middle, a smooth cubic bend, then flat: unity slope at zero.
    double ConsoleModel::knee (double x) const noexcept
    {
        const auto ceiling = 2.0 * kneeEnd / 3.0;
        const auto s = x / kneeEnd;

        if (s >= 1.0)  return ceiling;
        if (s <= -1.0) return -ceiling;
        return ceiling * (1.5 * s - 0.5 * s * s * s);
    }

    double ConsoleModel::kneeIntegral (double x) const noexcept
    {
        const double k = kneeEnd, ceiling = 2.0 * k / 3.0, a = std::abs (x);
        const auto inside = [k, ceiling] (double v) { return ceiling * (0.75 * v * v / k - 0.125 * v * v * v * v / (k * k * k)); };
        return a < k ? inside (a) : inside (k) + ceiling * (a - k);
    }

    float ConsoleModel::process (float x) noexcept
    {
        const auto low = lowBand.process (x);
        const auto coreLoss = low - transformer (low);
        const auto input = static_cast<double> (x - transformerAmount * coreLoss);
        const auto out = modelHelpers::antiderivativeAverage (input, previousInput,
                                                              [this] (double v) { return kneeIntegral (v); },
                                                              [this] (double v) { return knee (v); });
        previousInput = input;
        return static_cast<float> (out);
    }
}
