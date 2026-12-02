#pragma once

#include "dsp/LfoShape.h"

#include <optional>

namespace rubbish::lfoShapeEdits
{
    /** Where a point sits, for hit-testing: the index of the nearest point
        within reach of (x, y), all in shape units. */
    std::optional<int> findPoint (const LfoShape& shape, float x, float y, float reachX, float reachY);

    /** The section whose middle handle is within reach, if any. Flat and
        vertical sections have no handle (bending them would change nothing). */
    std::optional<int> findBendHandle (const LfoShape& shape, float x, float y, float reachX, float reachY);

    /** Where a section's bend handle is drawn: half way across, on the curve. */
    LfoPoint getBendHandlePosition (const LfoShape& shape, int sectionIndex);
    bool hasBendHandle (const LfoShape& shape, int sectionIndex);

    /** Adds a point and returns its index, or nothing if the shape is full. */
    std::optional<int> addPoint (LfoShape& shape, float x, float y);

    /** Moves a point, keeping it between its neighbours. The first and last points
        only move up and down, and always together, so the loop joins up. */
    void movePoint (LfoShape& shape, int pointIndex, float x, float y);

    /** Removes a point (never the first or last). */
    void deletePoint (LfoShape& shape, int pointIndex);

    void setBend (LfoShape& shape, int sectionIndex, float bend);

    /** Rounds x to the nearest grid line (divisions = 0 means no grid). */
    float snapToGrid (float x, int divisions) noexcept;
}
