#pragma once

#include "Character.h"

namespace rubbish
{
    /** Diode: the classic diode clipper circuit (a resistor into a capacitor with two
        silicon diodes across it), solved as the circuit itself rather than as a curve
        (Yeh, Abel & Smith, DAFx-07). The diodes give a firm but smooth knee, and the
        capacitor rounds the corners more the harder they conduct, so it goes thick rather
        than fizzy. Solved each sample with the trapezoidal rule and Newton's method.
        Push opens the capacitor's corner for sharper, harder clipping. */
    class DiodeModel
    {
    public:
        void prepare (double sampleRate) noexcept;
        void reset() noexcept;
        void setDrive (const DriveState& drive) noexcept;
        float process (float x) noexcept;

    private:
        double solve (double input) noexcept;

        static constexpr double thermalVoltage = 0.045;  // n * Vt, volts
        static constexpr double diodeScale = 2.5e-4;     // 2 * Is * R / (n * Vt) for 1N4148-ish diodes, 2.2k
        static constexpr float sensitivityDb = 3.5f;     // ~0.5 V peak into the diodes at Drive 0
        static constexpr int maxNewtonSteps = 12;
        static constexpr double maxNewtonStep = 2.0;    // thermal-voltage units

        double sampleRate = 48000.0;
        double halfStep = 0.0;        // (T/2) * 2 pi * cutoff
        float voltsPerUnit = 1.0f;
        double voltage = 0.0;         // across the capacitor, in thermal-voltage units
        double previousSlope = 0.0;
    };
}
