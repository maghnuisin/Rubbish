#pragma once

#include <juce_core/juce_core.h>

#include <array>

namespace rubbish
{
    /** One point of a drawn LFO shape. x is the position in the cycle (0..1),
        y the value (-1..+1). bend shapes the section from this point to the next:
        0 = straight, positive bows it upwards on screen, negative downwards. */
    struct LfoPoint
    {
        float x = 0.0f;
        float y = 0.0f;
        float bend = 0.0f;
    };

    /** A drawn LFO shape: up to 32 points from x = 0 to x = 1, kept in order.

        The first point always sits at x = 0 and the last at x = 1, at the same
        height, so the loop joins up. Two points may share an x, which makes an
        instant jump (a Ramp's drop or a Square's edge); the LFO smooths those.

        A plain value type with no allocation, so the audio thread can copy and
        read it freely. */
    class LfoShape
    {
    public:
        static constexpr int maxPoints = 32;
        static constexpr int minPoints = 2;

        /** A flat line at 0. */
        LfoShape() noexcept;

        int getNumPoints() const noexcept { return numPoints; }
        const LfoPoint& getPoint (int index) const noexcept;

        /** The value at a position in the cycle (only its fractional part counts). */
        float valueAt (double phase) const noexcept;

        /** The value of one section (from point index to index + 1) at a fraction t (0..1) along it. */
        float sectionValueAt (int sectionIndex, float t) const noexcept;

        /** Replaces every point. Invalid input is tidied rather than rejected:
            points are clamped to range and sorted, the ends are pinned to x = 0 and
            x = 1 and the last point takes the first point's height. */
        void setPoints (const LfoPoint* newPoints, int count) noexcept;

        /** Counts changes, so the audio side can tell a new drawing has arrived. */
        juce::uint32 getRevision() const noexcept { return revision; }
        void setRevision (juce::uint32 newRevision) noexcept { revision = newRevision; }

        bool hasSamePointsAs (const LfoShape& other) const noexcept;

    private:
        void tidy() noexcept;
        int findSection (double phase) const noexcept;

        std::array<LfoPoint, maxPoints> points {};
        int numPoints = 0;
        juce::uint32 revision = 0;
    };

    /** How far a bend of 1 curves a section: the section follows t^p or 1-(1-t)^p
        with p = 2^(bend * this). */
    inline constexpr float maxBendExponentOctaves = 4.0f;
}
