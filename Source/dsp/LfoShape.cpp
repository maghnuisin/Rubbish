#include "LfoShape.h"

#include <algorithm>
#include <cmath>

namespace rubbish
{
    namespace
    {
        // A power curve, like Serum's bends. "Fast start" climbs most of the way early;
        // "slow start" waits, then catches up. The two are mirror images.
        float bentFraction (float t, float bend, bool fastStart) noexcept
        {
            const auto exponent = std::exp2 (std::abs (bend) * maxBendExponentOctaves);

            if (fastStart)
                return 1.0f - std::pow (1.0f - t, exponent);

            return std::pow (t, exponent);
        }
    }

    LfoShape::LfoShape() noexcept
    {
        const LfoPoint flat[] { { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } };
        setPoints (flat, 2);
    }

    const LfoPoint& LfoShape::getPoint (int index) const noexcept
    {
        jassert (index >= 0 && index < numPoints);
        return points[static_cast<size_t> (juce::jlimit (0, numPoints - 1, index))];
    }

    void LfoShape::setPoints (const LfoPoint* newPoints, int count) noexcept
    {
        jassert (newPoints != nullptr && count >= minPoints);
        numPoints = juce::jlimit (0, maxPoints, newPoints != nullptr ? count : 0);
        std::copy (newPoints, newPoints + numPoints, points.begin());
        tidy();
    }

    void LfoShape::tidy() noexcept
    {
        if (numPoints < minPoints)
        {
            *this = LfoShape();
            return;
        }

        for (int i = 0; i < numPoints; ++i)
        {
            auto& p = points[static_cast<size_t> (i)];
            p.x = std::isfinite (p.x) ? juce::jlimit (0.0f, 1.0f, p.x) : 0.0f;
            p.y = std::isfinite (p.y) ? juce::jlimit (-1.0f, 1.0f, p.y) : 0.0f;
            p.bend = std::isfinite (p.bend) ? juce::jlimit (-1.0f, 1.0f, p.bend) : 0.0f;
        }

        std::stable_sort (points.begin(), points.begin() + numPoints,
                          [] (const LfoPoint& a, const LfoPoint& b) { return a.x < b.x; });

        auto& first = points.front();
        auto& last = points[static_cast<size_t> (numPoints - 1)];
        first.x = 0.0f;
        last.x = 1.0f;
        last.y = first.y;
        last.bend = 0.0f; // the last point starts no section
    }

    bool LfoShape::hasSamePointsAs (const LfoShape& other) const noexcept
    {
        if (numPoints != other.numPoints)
            return false;

        for (int i = 0; i < numPoints; ++i)
        {
            const auto& a = points[static_cast<size_t> (i)];
            const auto& b = other.points[static_cast<size_t> (i)];

            if (! juce::exactlyEqual (a.x, b.x) || ! juce::exactlyEqual (a.y, b.y) || ! juce::exactlyEqual (a.bend, b.bend))
                return false;
        }

        return true;
    }

    // The last section whose start is at or before the phase. With two points at the
    // same x, this lands after the jump.
    int LfoShape::findSection (double phase) const noexcept
    {
        const auto x = static_cast<float> (phase);
        int section = 0;

        for (int i = 1; i < numPoints - 1; ++i)
        {
            if (points[static_cast<size_t> (i)].x > x)
                break;

            section = i;
        }

        return section;
    }

    float LfoShape::sectionValueAt (int sectionIndex, float t) const noexcept
    {
        const auto index = static_cast<size_t> (juce::jlimit (0, numPoints - 2, sectionIndex));
        const auto& from = points[index];
        const auto& to = points[index + 1];
        const auto rise = to.y - from.y;

        if (from.bend == 0.0f || rise == 0.0f)
            return from.y + rise * t;

        const auto bowsUpwards = from.bend > 0.0f;
        const auto fastStart = bowsUpwards == (rise > 0.0f);
        return from.y + rise * bentFraction (juce::jlimit (0.0f, 1.0f, t), from.bend, fastStart);
    }

    float LfoShape::valueAt (double phase) const noexcept
    {
        const auto wrapped = phase - std::floor (phase);
        const auto section = findSection (wrapped);
        const auto& from = points[static_cast<size_t> (section)];
        const auto& to = points[static_cast<size_t> (section + 1)];
        const auto width = to.x - from.x;

        if (width <= 0.0f)
            return to.y;

        return sectionValueAt (section, static_cast<float> ((wrapped - from.x) / width));
    }
}
