#include "Lfo.h"

#include <cmath>

namespace rubbish
{
    namespace
    {
        double fractionalPart (double value) noexcept
        {
            return value - std::floor (value);
        }
    }

    void Lfo::prepare (double newSampleRate)
    {
        jassert (newSampleRate > 0.0);
        sampleRate = newSampleRate;
        crossfadeStep = static_cast<float> (1.0 / (drawingCrossfadeSeconds * sampleRate));
        setModifiers (modifiers, 1.0);
        reset();
    }

    void Lfo::reset() noexcept
    {
        hasStarted = false;
        smoothedValue = 0.0f;
        crossfade = 1.0f;
    }

    void Lfo::setModifiers (const LfoModifiers& newModifiers, double cycleSeconds) noexcept
    {
        modifiers = newModifiers;
        const auto smoothingSeconds = minimumSmoothingSeconds
                                      + static_cast<double> (juce::jlimit (0.0f, 1.0f, modifiers.smooth))
                                          * maximumSmoothingCycles * juce::jmax (0.0, cycleSeconds);
        smoothingCoefficient = static_cast<float> (std::exp (-1.0 / (smoothingSeconds * sampleRate)));
    }

    void Lfo::setDrawing (const LfoShape& newDrawing) noexcept
    {
        if (hasDrawing && newDrawing.getRevision() == drawing.getRevision())
            return;

        // The first drawing (and any while silent) takes over at once; later ones crossfade.
        previousDrawing = hasDrawing ? drawing : newDrawing;
        drawing = newDrawing;
        crossfade = hasDrawing && hasStarted ? 0.0f : 1.0f;
        hasDrawing = true;
    }

    float Lfo::next (double cyclePosition) noexcept
    {
        const auto target = applyOffsetAndPolarity (shapeAt (cyclePosition) + modifiers.jitter * jitterAt (cyclePosition));

        if (! hasStarted)
        {
            smoothedValue = target;
            hasStarted = true;
        }

        smoothedValue = target + smoothingCoefficient * (smoothedValue - target);
        return smoothedValue;
    }

    float Lfo::applyOffsetAndPolarity (float value) const noexcept
    {
        const auto bipolar = juce::jlimit (-1.0f, 1.0f, value + modifiers.offset);
        return modifiers.unipolar ? 0.5f * (bipolar + 1.0f) : bipolar;
    }

    float Lfo::shapeAt (double cyclePosition) noexcept
    {
        if (modifiers.mode == LfoMode::random)
            return randomWanderAt (cyclePosition);

        return drawingAt (cyclePosition);
    }

    float Lfo::drawingAt (double cyclePosition) noexcept
    {
        const auto phase = fractionalPart (cyclePosition);
        const auto current = drawing.valueAt (phase);

        if (crossfade >= 1.0f)
            return current;

        const auto previous = previousDrawing.valueAt (phase);
        const auto blended = previous + (current - previous) * crossfade;
        crossfade = juce::jmin (1.0f, crossfade + crossfadeStep);
        return blended;
    }

    // Glides smoothly from one random point to the next, one point per cycle.
    float Lfo::randomWanderAt (double cyclePosition) const noexcept
    {
        const auto cycleIndex = static_cast<juce::int64> (std::floor (cyclePosition));
        const auto blend = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi
                                                   * static_cast<float> (fractionalPart (cyclePosition)));
        const auto from = randomPointFor (cycleIndex, 0);
        const auto to = randomPointFor (cycleIndex + 1, 0);
        return from + (to - from) * blend;
    }

    // Rough random steps, several per cycle; Smooth rounds them off.
    float Lfo::jitterAt (double cyclePosition) const noexcept
    {
        const auto step = static_cast<juce::int64> (std::floor (cyclePosition * jitterPointsPerCycle));
        return randomPointFor (step, 1);
    }

    float Lfo::randomPointFor (juce::int64 index, int stream) const noexcept
    {
        // A small integer hash (splitmix64): repeatable, allocation-free, and well spread.
        // Stream 0 keeps version 2's Random wander points exactly.
        auto x = static_cast<juce::uint64> (index)
                 + 0x9e3779b97f4a7c15ull * static_cast<juce::uint64> (seed + 1 + 1000 * stream);
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ull;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebull;
        x = x ^ (x >> 31);

        const auto unit = static_cast<float> (x >> 40) / static_cast<float> (1ull << 24); // 0..1
        return unit * 2.0f - 1.0f;
    }
}
