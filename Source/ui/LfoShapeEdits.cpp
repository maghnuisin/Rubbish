#include "LfoShapeEdits.h"

#include <array>
#include <cmath>

namespace rubbish::lfoShapeEdits
{
    namespace
    {
        using PointList = std::array<LfoPoint, LfoShape::maxPoints>;

        int copyPoints (const LfoShape& shape, PointList& points)
        {
            for (int i = 0; i < shape.getNumPoints(); ++i)
                points[static_cast<size_t> (i)] = shape.getPoint (i);

            return shape.getNumPoints();
        }

        // Distance in "reach" units, so x and y can have different reach.
        float scaledDistance (float dx, float dy, float reachX, float reachY)
        {
            return std::hypot (dx / reachX, dy / reachY);
        }

        bool isEnd (const LfoShape& shape, int pointIndex)
        {
            return pointIndex == 0 || pointIndex == shape.getNumPoints() - 1;
        }
    }

    std::optional<int> findPoint (const LfoShape& shape, float x, float y, float reachX, float reachY)
    {
        std::optional<int> nearest;
        auto nearestDistance = 1.0f;

        for (int i = 0; i < shape.getNumPoints(); ++i)
        {
            const auto& p = shape.getPoint (i);

            if (const auto d = scaledDistance (p.x - x, p.y - y, reachX, reachY); d <= nearestDistance)
            {
                nearestDistance = d;
                nearest = i;
            }
        }

        return nearest;
    }

    bool hasBendHandle (const LfoShape& shape, int sectionIndex)
    {
        if (sectionIndex < 0 || sectionIndex >= shape.getNumPoints() - 1)
            return false;

        const auto& from = shape.getPoint (sectionIndex);
        const auto& to = shape.getPoint (sectionIndex + 1);
        return to.x > from.x && ! juce::exactlyEqual (to.y, from.y);
    }

    LfoPoint getBendHandlePosition (const LfoShape& shape, int sectionIndex)
    {
        const auto& from = shape.getPoint (sectionIndex);
        const auto& to = shape.getPoint (sectionIndex + 1);
        return { 0.5f * (from.x + to.x), shape.sectionValueAt (sectionIndex, 0.5f), from.bend };
    }

    std::optional<int> findBendHandle (const LfoShape& shape, float x, float y, float reachX, float reachY)
    {
        for (int section = 0; section < shape.getNumPoints() - 1; ++section)
        {
            if (! hasBendHandle (shape, section))
                continue;

            const auto handle = getBendHandlePosition (shape, section);

            if (scaledDistance (handle.x - x, handle.y - y, reachX, reachY) <= 1.0f)
                return section;
        }

        return std::nullopt;
    }

    std::optional<int> addPoint (LfoShape& shape, float x, float y)
    {
        if (shape.getNumPoints() >= LfoShape::maxPoints)
            return std::nullopt;

        PointList points {};
        auto count = copyPoints (shape, points);

        // Insert after every point at or before x, but never after the closing point.
        int index = 1;
        while (index < count - 1 && points[static_cast<size_t> (index)].x <= x)
            ++index;

        for (int i = count; i > index; --i)
            points[static_cast<size_t> (i)] = points[static_cast<size_t> (i - 1)];

        // The new point inherits the bend of the section it splits, so the look barely changes.
        points[static_cast<size_t> (index)] = { juce::jlimit (0.0f, 1.0f, x), juce::jlimit (-1.0f, 1.0f, y),
                                                points[static_cast<size_t> (index - 1)].bend };
        shape.setPoints (points.data(), ++count);
        return index;
    }

    void movePoint (LfoShape& shape, int pointIndex, float x, float y)
    {
        PointList points {};
        const auto count = copyPoints (shape, points);

        if (pointIndex < 0 || pointIndex >= count)
            return;

        const auto clampedY = juce::jlimit (-1.0f, 1.0f, y);

        if (isEnd (shape, pointIndex))
        {
            points.front().y = clampedY;
            points[static_cast<size_t> (count - 1)].y = clampedY;
        }
        else
        {
            const auto lowest = points[static_cast<size_t> (pointIndex - 1)].x;
            const auto highest = points[static_cast<size_t> (pointIndex + 1)].x;
            points[static_cast<size_t> (pointIndex)].x = juce::jlimit (lowest, highest, x);
            points[static_cast<size_t> (pointIndex)].y = clampedY;
        }

        shape.setPoints (points.data(), count);
    }

    void deletePoint (LfoShape& shape, int pointIndex)
    {
        if (isEnd (shape, pointIndex) || shape.getNumPoints() <= LfoShape::minPoints)
            return;

        PointList points {};
        auto count = copyPoints (shape, points);

        for (int i = pointIndex; i < count - 1; ++i)
            points[static_cast<size_t> (i)] = points[static_cast<size_t> (i + 1)];

        shape.setPoints (points.data(), --count);
    }

    void setBend (LfoShape& shape, int sectionIndex, float bend)
    {
        PointList points {};
        const auto count = copyPoints (shape, points);

        if (sectionIndex < 0 || sectionIndex >= count - 1)
            return;

        points[static_cast<size_t> (sectionIndex)].bend = juce::jlimit (-1.0f, 1.0f, bend);
        shape.setPoints (points.data(), count);
    }

    float snapToGrid (float x, int divisions) noexcept
    {
        if (divisions <= 0)
            return x;

        return std::round (x * static_cast<float> (divisions)) / static_cast<float> (divisions);
    }
}
