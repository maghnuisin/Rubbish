#include "TubeModel.h"

#include <algorithm>
#include <cmath>

namespace rubbish
{
    void TubeModel::prepare (double sampleRate) noexcept
    {
        gridCurrent.prepare (gridAttackSeconds, gridReleaseSeconds, sampleRate);
        setDrive ({});
        reset();
    }

    void TubeModel::reset() noexcept
    {
        gridCurrent.reset();
        previousGridVoltage = 0.0;
    }

    void TubeModel::setDrive (const DriveState& drive) noexcept
    {
        restingBias = modelHelpers::lerp (0.35f, 0.5f, drive.push);
        inputScale = 1.0f / smallSignalGain (restingBias);
        clamping = modelHelpers::lerp (0.5f, 0.7f, drive.push);
    }

    // The curve's slope at the resting point.
    float TubeModel::smallSignalGain (float bias) noexcept
    {
        const auto centre = std::tanh (bias);
        return (1.0f - centre * centre) / (1.0f + centre);
    }

    float TubeModel::process (float x) noexcept
    {
        const auto overshoot = gridCurrent.process (std::max (0.0f, x - gridThreshold));
        const auto shift = clamping * overshoot;   // always less than the peak, so never silent

        const auto gridVoltage = static_cast<double> ((x - shift) * inputScale + restingBias);
        const auto curve = modelHelpers::antiderivativeAverage (gridVoltage, previousGridVoltage, modelHelpers::logCosh,
                                                                [] (double v) { return std::tanh (v); });
        previousGridVoltage = gridVoltage;

        const auto centre = std::tanh (static_cast<double> (restingBias - shift * inputScale));
        return static_cast<float> ((curve - centre) / (1.0 + std::tanh (static_cast<double> (restingBias))));
    }
}
