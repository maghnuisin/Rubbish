#include "DiodeModel.h"

#include "ModelHelpers.h"

#include <algorithm>
#include <cmath>

namespace rubbish
{
    void DiodeModel::prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        voltsPerUnit = modelHelpers::decibelsToGain (sensitivityDb);
        setDrive ({});
        reset();
    }

    void DiodeModel::reset() noexcept
    {
        voltage = 0.0;
        previousSlope = 0.0;
    }

    void DiodeModel::setDrive (const DriveState& drive) noexcept
    {
        const auto cutoffHz = std::min (static_cast<double> (modelHelpers::lerp (12000.0f, 18000.0f, drive.push)),
                                        0.4 * sampleRate);
        halfStep = 3.14159265358979 * cutoffHz / sampleRate;
    }

    // C dV/dt = (Vin - V) / R - 2 Is sinh(V / nVt), scaled by nVt and solved implicitly.
    double DiodeModel::solve (double input) noexcept
    {
        // The answer can never be beyond where the diodes alone would hold the input
        // (v + k sinh v = input), so keep every guess inside that, and limit each step:
        // a wild first guess on a huge jump would otherwise overflow sinh.
        const auto limit = std::asinh (std::abs (input) / diodeScale) + 1.0;
        auto v = std::clamp (voltage, -limit, limit);

        for (int i = 0; i < maxNewtonSteps; ++i)
        {
            const auto error = v - voltage - halfStep * ((input - v - diodeScale * std::sinh (v)) + previousSlope);
            const auto derivative = 1.0 + halfStep * (1.0 + diodeScale * std::cosh (v));
            const auto correction = std::clamp (error / derivative, -maxNewtonStep, maxNewtonStep);
            v = std::clamp (v - correction, -limit, limit);

            if (std::abs (correction) < 1.0e-9)
                break;
        }

        return v;
    }

    // Scaled so quiet signals pass at their original level.
    float DiodeModel::process (float x) noexcept
    {
        const auto input = static_cast<double> (x) * voltsPerUnit / thermalVoltage;
        const auto v = solve (input);
        previousSlope = input - v - diodeScale * std::sinh (v);
        voltage = v;
        return static_cast<float> (v * thermalVoltage / voltsPerUnit);
    }
}
