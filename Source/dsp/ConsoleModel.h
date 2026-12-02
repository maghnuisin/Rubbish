#pragma once

#include "Character.h"
#include "ModelHelpers.h"

namespace rubbish
{
    /** Console: stays clean, then bends over firmly (a cubic knee), which keeps transients
        punchy. A transformer stage in front saturates the low end first, as an iron core
        does (its flux follows the low frequencies), adding weight and a little even-harmonic
        thickness in the bass. Push brings the knee in sooner and leans on the transformer.
        The knee is antialiased with first-order antiderivative antialiasing. */
    class ConsoleModel
    {
    public:
        void prepare (double sampleRate) noexcept;
        void reset() noexcept;
        void setDrive (const DriveState& drive) noexcept;
        float process (float x) noexcept;

    private:
        float transformer (float lowBand) const noexcept;
        double knee (double x) const noexcept;
        double kneeIntegral (double x) const noexcept;

        static constexpr float transformerCornerHz = 150.0f;
        static constexpr float coreSaturation = 1.5f;
        static constexpr float coreAsymmetry = 0.15f;

        modelHelpers::OnePoleLowPass lowBand;
        float kneeEnd = 1.5f;
        float transformerAmount = 0.4f;
        double previousInput = 0.0;
    };
}
