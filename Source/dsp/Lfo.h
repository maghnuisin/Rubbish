#pragma once

#include "LfoShape.h"

#include <juce_core/juce_core.h>

namespace rubbish
{
    /** Draw = play the drawn shape; Random = a smooth random wander. Matches lfoModeNames. */
    enum class LfoMode
    {
        draw = 0,
        random
    };

    /** The knob settings that change how one LFO's wave comes out (speed and timing live in LfoBank). */
    struct LfoModifiers
    {
        LfoMode mode = LfoMode::draw;
        float smooth = 0.0f;  // 0 to 1
        float jitter = 0.0f;  // 0 to 1
        float offset = 0.0f;  // -1 to +1
        bool unipolar = false;
    };

    /** One LFO. The caller says where in its cycle it is (so tempo sync and free
        running share one LFO), and it returns -1..+1 (or 0..+1 when Unipolar).

        Everything random comes from the cycle position, so with Sync on the same
        bar always moves the same way. A new drawing crossfades in, and the output
        is always lightly smoothed, so drawn jumps, edits, mode changes and Sync
        jumps never click. */
    class Lfo
    {
    public:
        explicit Lfo (int randomSeed) noexcept : seed (randomSeed) {}

        void prepare (double sampleRate);
        void reset() noexcept;

        /** cycleSeconds is how long one cycle currently lasts; Smooth scales with it. */
        void setModifiers (const LfoModifiers& newModifiers, double cycleSeconds) noexcept;

        /** Cheap to call every block: it only reacts when the drawing's revision changes. */
        void setDrawing (const LfoShape& newDrawing) noexcept;

        /** cyclePosition counts whole cycles; only its fractional part (and, for
            the random parts, which cycle it is) matters. */
        float next (double cyclePosition) noexcept;

    private:
        float shapeAt (double cyclePosition) noexcept;
        float drawingAt (double cyclePosition) noexcept;
        float randomWanderAt (double cyclePosition) const noexcept;
        float jitterAt (double cyclePosition) const noexcept;
        float randomPointFor (juce::int64 index, int stream) const noexcept;
        float applyOffsetAndPolarity (float value) const noexcept;

        static constexpr double minimumSmoothingSeconds = 0.005;
        static constexpr double maximumSmoothingCycles = 0.25; // Smooth at 100% glides over a quarter cycle
        static constexpr double drawingCrossfadeSeconds = 0.03;
        static constexpr int jitterPointsPerCycle = 16;

        const int seed;
        double sampleRate = 44100.0;
        LfoModifiers modifiers;
        LfoShape drawing;
        LfoShape previousDrawing;
        bool hasDrawing = false;
        float crossfadeStep = 1.0f;
        float crossfade = 1.0f; // 1 = only the current drawing
        float smoothingCoefficient = 0.0f;
        float smoothedValue = 0.0f;
        bool hasStarted = false;
    };
}
