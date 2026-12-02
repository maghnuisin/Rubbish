#include "LegacyLfoWaves.h"
#include "dsp/LfoStartingShapes.h"

#include <vector>
#include <cmath>

namespace rubbish
{
    namespace
    {
        constexpr int tracedPoints = LfoShape::maxPoints - 1; // leaves room for the closing point

        double fractionalPart (double value) noexcept
        {
            return value - std::floor (value);
        }

        // Version 3's maths, kept only to convert old projects.
        double riseFraction (float curve) noexcept
        {
            return 0.5 - 0.45 * static_cast<double> (juce::jlimit (-1.0f, 1.0f, curve));
        }

        double warpFromTrough (double sinceTrough, double rise) noexcept
        {
            if (sinceTrough < rise)
                return 0.5 * sinceTrough / rise;

            return 0.5 + 0.5 * (sinceTrough - rise) / (1.0 - rise);
        }

        double legacyValueAt (LegacyLfoShape shape, float curve, double phase) noexcept
        {
            if (shape == LegacyLfoShape::ramp)
                return 2.0 * std::pow (phase, std::exp2 (-2.0 * static_cast<double> (curve))) - 1.0;

            const auto warped = warpFromTrough (fractionalPart (phase + 0.25), riseFraction (curve));

            if (shape == LegacyLfoShape::triangle)
                return 1.0 - 4.0 * std::abs (warped - 0.5);

            return -std::cos (juce::MathConstants<double>::twoPi * warped);
        }

        LfoStartingShape matchingStartingShape (LegacyLfoShape shape) noexcept
        {
            switch (shape)
            {
                case LegacyLfoShape::triangle: return LfoStartingShape::triangle;
                case LegacyLfoShape::ramp:     return LfoStartingShape::rampUp;
                case LegacyLfoShape::smooth:
                case LegacyLfoShape::randomWander:
                default:                       return LfoStartingShape::smooth;
            }
        }

        constexpr int denseSamples = 4096;

        // Squared distance from point p to the straight line a-b, in shape units.
        double distanceSquared (const LfoPoint& p, const LfoPoint& a, const LfoPoint& b) noexcept
        {
            const auto dx = static_cast<double> (b.x - a.x), dy = static_cast<double> (b.y - a.y);
            const auto px = static_cast<double> (p.x - a.x), py = static_cast<double> (p.y - a.y);
            const auto lengthSquared = dx * dx + dy * dy;
            const auto along = lengthSquared > 0.0 ? juce::jlimit (0.0, 1.0, (px * dx + py * dy) / lengthSquared) : 0.0;
            const auto ex = px - along * dx, ey = py - along * dy;
            return ex * ex + ey * ey;
        }

        // Ramer-Douglas-Peucker: keeps the dense points that stray furthest from the
        // straight line between their neighbours, so corners and tight bends get points.
        void markKeptPoints (const std::vector<LfoPoint>& dense, int from, int to, double tolerance, std::vector<bool>& keep)
        {
            double worst = -1.0;
            int worstIndex = -1;

            for (int i = from + 1; i < to; ++i)
            {
                const auto d = distanceSquared (dense[static_cast<size_t> (i)], dense[static_cast<size_t> (from)],
                                                dense[static_cast<size_t> (to)]);
                if (d > worst) { worst = d; worstIndex = i; }
            }

            if (worstIndex < 0 || worst <= tolerance * tolerance)
                return;

            keep[static_cast<size_t> (worstIndex)] = true;
            markKeptPoints (dense, from, worstIndex, tolerance, keep);
            markKeptPoints (dense, worstIndex, to, tolerance, keep);
        }

        std::vector<LfoPoint> simplify (const std::vector<LfoPoint>& dense, double tolerance)
        {
            std::vector<bool> keep (dense.size(), false);
            keep.front() = keep.back() = true;
            markKeptPoints (dense, 0, static_cast<int> (dense.size()) - 1, tolerance, keep);

            std::vector<LfoPoint> kept;
            for (size_t i = 0; i < dense.size(); ++i)
                if (keep[i])
                    kept.push_back (dense[i]);

            return kept;
        }

        // Samples just before the end of the cycle, so a Ramp's last point is its top;
        // the closing point (back at the start's height) then makes the jump.
        std::vector<LfoPoint> sampleDensely (LegacyLfoShape shape, float curve)
        {
            std::vector<LfoPoint> dense;
            constexpr double justBeforeEnd = 1.0 - 1.0e-9;

            for (int i = 0; i <= denseSamples; ++i)
            {
                const auto x = static_cast<double> (i) / denseSamples;
                dense.push_back ({ static_cast<float> (x), static_cast<float> (legacyValueAt (shape, curve, juce::jmin (x, justBeforeEnd))), 0.0f });
            }

            return dense;
        }

        // Largest gap, across one section, between the drawing and the dense samples.
        double sectionError (const LfoShape& shape, int section, const std::vector<LfoPoint>& dense)
        {
            const auto& from = shape.getPoint (section);
            const auto& to = shape.getPoint (section + 1);
            const auto width = to.x - from.x;
            double worst = 0.0;

            if (width <= 0.0f)
                return 0.0;

            for (const auto& p : dense)
                if (p.x > from.x && p.x < to.x)
                    worst = juce::jmax (worst, static_cast<double> (std::abs (shape.sectionValueAt (section, (p.x - from.x) / width) - p.y)));

            return worst;
        }

        // Tries every bend (in steps of 0.005) on each section and keeps the closest fit,
        // so curved waves follow the old shape rather than a chain of straight lines.
        LfoShape fitBends (const std::vector<LfoPoint>& points, const std::vector<LfoPoint>& dense)
        {
            auto fitted = points;
            LfoShape shape;
            shape.setPoints (fitted.data(), static_cast<int> (fitted.size()));

            for (int section = 0; section + 1 < shape.getNumPoints(); ++section)
            {
                auto bestBend = 0.0f;
                auto bestError = sectionError (shape, section, dense);

                for (int step = -200; step <= 200; ++step)
                {
                    fitted[static_cast<size_t> (section)].bend = static_cast<float> (step) * 0.005f;
                    shape.setPoints (fitted.data(), static_cast<int> (fitted.size()));

                    if (const auto error = sectionError (shape, section, dense); error < bestError)
                    {
                        bestError = error;
                        bestBend = fitted[static_cast<size_t> (section)].bend;
                    }
                }

                fitted[static_cast<size_t> (section)].bend = bestBend;
                shape.setPoints (fitted.data(), static_cast<int> (fitted.size()));
            }

            return shape;
        }

        // Finds the tightest fit that still leaves room for the closing point.
        LfoShape traceLegacyWave (LegacyLfoShape shape, float curve)
        {
            const auto dense = sampleDensely (shape, curve);
            double tolerance = 1.0e-4;
            auto kept = simplify (dense, tolerance);

            while (static_cast<int> (kept.size()) > tracedPoints)
            {
                tolerance *= 1.25;
                kept = simplify (dense, tolerance);
            }

            kept.push_back ({ 1.0f, kept.front().y, 0.0f });
            return fitBends (kept, dense);
        }
    }

    LfoShape convertLegacyWave (LegacyLfoShape shape, float curve)
    {
        constexpr float straightEnough = 0.0005f; // Curve knob steps were 0.1%

        if (shape == LegacyLfoShape::randomWander || std::abs (curve) < straightEnough)
            return makeStartingShape (matchingStartingShape (shape));

        return traceLegacyWave (shape, curve);
    }
}
