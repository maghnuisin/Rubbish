#pragma once

#include "dsp/LfoShape.h"

namespace rubbish
{
    /** Version 2-3 LFO Shape menu entries, in their saved order. */
    enum class LegacyLfoShape
    {
        smooth = 0,
        triangle,
        ramp,
        randomWander
    };

    /** Turns an old Shape + Curve setting (curve -1..+1) into a drawing that moves
        the same way. With Curve at 0 this is the matching starting shape; otherwise
        the old wave is traced with up to 31 straight sections, placed where it bends most.
        Runs only when a project opens (it allocates). */
    LfoShape convertLegacyWave (LegacyLfoShape shape, float curve);
}
