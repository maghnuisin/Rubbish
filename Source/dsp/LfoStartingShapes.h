#pragma once

#include "LfoShape.h"

namespace rubbish
{
    /** The ready-made shapes you can load onto an LFO display and then reshape.
        Order matches lfoStartingShapeNames in Parameters.h. */
    enum class LfoStartingShape
    {
        smooth = 0,
        triangle,
        rampUp,
        rampDown,
        square
    };

    inline constexpr int numLfoStartingShapes = 5;

    /** Smooth, Triangle and Ramp up match version 2-3's waves (Smooth within about 1.4%,
        which can't be heard). All start at the point version 2's LFOs started. */
    LfoShape makeStartingShape (LfoStartingShape shape) noexcept;
}
