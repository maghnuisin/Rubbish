#include "LfoStartingShapes.h"

namespace rubbish
{
    namespace
    {
        // A power-curve section with this bend follows a quarter of a sine wave to
        // within 1.4% (fitted offline: exponent 1.745 = 2^(0.2008 * 4)).
        constexpr float sineQuarterBend = 0.2008f;

        template <size_t N>
        LfoShape fromPoints (const LfoPoint (&points)[N]) noexcept
        {
            LfoShape shape;
            shape.setPoints (points, static_cast<int> (N));
            return shape;
        }
    }

    LfoShape makeStartingShape (LfoStartingShape shape) noexcept
    {
        constexpr auto b = sineQuarterBend;

        switch (shape)
        {
            case LfoStartingShape::triangle:
                return fromPoints ({ { 0.0f, 0.0f, 0.0f }, { 0.25f, 1.0f, 0.0f }, { 0.75f, -1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } });

            // Ramps and Square jump back at the end: two points share x = 1.
            case LfoStartingShape::rampUp:
                return fromPoints ({ { 0.0f, -1.0f, 0.0f }, { 1.0f, 1.0f, 0.0f }, { 1.0f, -1.0f, 0.0f } });

            case LfoStartingShape::rampDown:
                return fromPoints ({ { 0.0f, 1.0f, 0.0f }, { 1.0f, -1.0f, 0.0f }, { 1.0f, 1.0f, 0.0f } });

            case LfoStartingShape::square:
                return fromPoints ({ { 0.0f, 1.0f, 0.0f }, { 0.5f, 1.0f, 0.0f }, { 0.5f, -1.0f, 0.0f },
                                     { 1.0f, -1.0f, 0.0f }, { 1.0f, 1.0f, 0.0f } });

            case LfoStartingShape::smooth:
            default:
                // Starts in the middle going up, like version 2's Smooth.
                return fromPoints ({ { 0.0f, 0.0f, b }, { 0.25f, 1.0f, b }, { 0.5f, 0.0f, -b },
                                     { 0.75f, -1.0f, -b }, { 1.0f, 0.0f, 0.0f } });
        }
    }
}
