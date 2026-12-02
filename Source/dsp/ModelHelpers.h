#pragma once

#include <cmath>

// Small building blocks shared by the Character models. Plain C++ (no JUCE) so the
// models can also be compiled into the offline test tools.
namespace rubbish::modelHelpers
{
    inline float decibelsToGain (float db) noexcept { return std::pow (10.0f, db / 20.0f); }

    inline float lerp (float from, float to, float amount) noexcept { return from + amount * (to - from); }

    /** One-pole coefficient for a time constant: the fraction of the old value kept per sample. */
    inline float timeConstantCoefficient (double seconds, double sampleRate) noexcept
    {
        return static_cast<float> (std::exp (-1.0 / (seconds * sampleRate)));
    }

    /** log(cosh(x)), the integral of tanh, computed without overflow for large x. */
    inline double logCosh (double x) noexcept
    {
        const auto a = std::abs (x);
        return a + std::log1p (std::exp (-2.0 * a)) - 0.6931471805599453;
    }

    /** First-order antiderivative antialiasing (Parker, Zavalishin & Le Bivic, DAFx-16):
        instead of the curve's value at this sample, output its average between the previous
        input and this one, F(x1) - F(x0) / (x1 - x0), where F is the curve's integral.
        That removes much of the aliasing a sharp curve creates. Near-equal inputs fall back
        to the curve at the midpoint, where the division would lose precision. */
    template <typename Integral, typename Curve>
    double antiderivativeAverage (double x, double previousX, Integral integral, Curve curve) noexcept
    {
        const auto step = x - previousX;
        if (std::abs (step) < 1.0e-5)
            return curve (0.5 * (x + previousX));
        return (integral (x) - integral (previousX)) / step;
    }

    /** Topology-preserving (zero-delay-feedback) one-pole low-pass. Unlike a direct-form
        filter it stays well-behaved while its cutoff moves (Zavalishin, "The Art of VA
        Filter Design"), which matters because the cutoff follows Drive. */
    class OnePoleLowPass
    {
    public:
        void setCutoff (float cutoffHz, double sampleRate) noexcept
        {
            const auto g = std::tan (3.14159265358979 * cutoffHz / sampleRate);
            gain = static_cast<float> (g / (1.0 + g));
        }

        void reset() noexcept { state = 0.0f; }

        float process (float x) noexcept
        {
            const auto v = gain * (x - state);
            const auto y = v + state;
            state = y + v;
            return y;
        }

    private:
        float gain = 0.0f;
        float state = 0.0f;
    };

    /** Envelope follower with separate attack and release (peak-sensing, one-pole). */
    class EnvelopeFollower
    {
    public:
        void prepare (double attackSeconds, double releaseSeconds, double sampleRate) noexcept
        {
            attack = timeConstantCoefficient (attackSeconds, sampleRate);
            release = timeConstantCoefficient (releaseSeconds, sampleRate);
        }

        void reset() noexcept { envelope = 0.0f; }

        float process (float x) noexcept
        {
            const auto level = std::abs (x);
            const auto coefficient = level > envelope ? attack : release;
            envelope = level + coefficient * (envelope - level);
            return envelope;
        }

    private:
        float attack = 0.0f, release = 0.0f, envelope = 0.0f;
    };
}
