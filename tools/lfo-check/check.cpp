// Offline checks for Rubbish's drawn LFO shapes, compiled against the plugin's own code.
// Checks: starting shapes match version 3's waves; old Shape + Curve settings convert to
// drawings that move the same way; untidy drawings are tidied; drawings survive saving
// and reopening; old projects upgrade (Random wander -> Random mode); a new drawing
// crossfades in without a jump.
// Build and run: cmake -B build -DRUBBISH_BUILD_CHECKS=ON && cmake --build build --target RubbishLfoCheck
//                build/RubbishLfoCheck_artefacts/Release/RubbishLfoCheck
#include "LegacyLfoWaves.h"
#include "LfoShapeSerialiser.h"
#include "StateMigration.h"
#include "dsp/Lfo.h"
#include "ui/LfoShapeEdits.h"

#include <cmath>
#include <cstdio>

using namespace rubbish;

namespace
{
    int failures = 0;

    void expect (bool ok, const char* what, double measured)
    {
        std::printf ("%s  %-58s %.5f\n", ok ? "PASS" : "FAIL", what, measured);
        failures += ok ? 0 : 1;
    }

    // Version 3's waves, copied from the old Lfo.cpp, as the reference.
    double oldWave (int shape, double curve, double phase)
    {
        if (shape == 2)
            return 2.0 * std::pow (phase, std::exp2 (-2.0 * curve)) - 1.0;

        const auto rise = 0.5 - 0.45 * curve;
        const auto since = std::fmod (phase + 0.25, 1.0);
        const auto warped = since < rise ? 0.5 * since / rise : 0.5 + 0.5 * (since - rise) / (1.0 - rise);

        if (shape == 1)
            return 1.0 - 4.0 * std::abs (warped - 0.5);

        return -std::cos (juce::MathConstants<double>::twoPi * warped);
    }

    // Largest difference over a cycle, skipping the instant a Ramp jumps back.
    double worstDifference (const LfoShape& drawing, int shape, double curve)
    {
        double worst = 0.0;

        for (int i = 0; i < 20000; ++i)
        {
            const auto phase = i / 20000.0;
            worst = std::max (worst, std::abs (drawing.valueAt (phase) - oldWave (shape, curve, phase)));
        }

        return worst;
    }

    void checkLegacyConversions()
    {
        const char* names[] = { "Smooth", "Triangle", "Ramp" };

        for (int shape = 0; shape < 3; ++shape)
            for (const auto curve : { 0.0, 0.5, -0.8 })
            {
                const auto drawing = convertLegacyWave (static_cast<LegacyLfoShape> (shape), static_cast<float> (curve));
                const auto worst = worstDifference (drawing, shape, curve);
                const auto straight = std::abs (curve) < 1.0e-9;
                const auto limit = straight && shape == 0 ? 0.015 : (straight ? 1.0e-5 : 0.02);
                char label[96];
                std::snprintf (label, sizeof (label), "old %s, Curve %+.0f%%: worst difference (of 2.0 travel)", names[shape], curve * 100.0);
                expect (worst <= limit, label, worst);
            }
    }

    void checkTidying()
    {
        const LfoPoint messy[] { { 0.7f, 2.0f, 5.0f }, { 0.2f, 0.5f, 0.0f }, { 0.4f, std::nanf (""), 0.3f }, { 0.9f, -0.3f, 0.0f } };
        LfoShape shape;
        shape.setPoints (messy, 4);

        const auto& first = shape.getPoint (0);
        const auto& last = shape.getPoint (shape.getNumPoints() - 1);
        expect (juce::exactlyEqual (first.x, 0.0f) && juce::exactlyEqual (last.x, 1.0f), "ends pinned to x = 0 and x = 1", last.x - first.x);
        expect (juce::exactlyEqual (last.y, first.y), "last point at the first point's height", last.y - first.y);

        bool inRange = true;
        for (int i = 0; i < shape.getNumPoints(); ++i)
        {
            const auto& p = shape.getPoint (i);
            inRange = inRange && p.y >= -1.0f && p.y <= 1.0f && p.bend >= -1.0f && p.bend <= 1.0f
                      && (i == 0 || p.x >= shape.getPoint (i - 1).x);
        }
        expect (inRange, "points sorted, values and bends clamped, NaN removed", 0.0);

        bool finite = true;
        for (int i = 0; i <= 1000; ++i)
            finite = finite && std::isfinite (shape.valueAt (i / 1000.0));
        expect (finite, "every value finite", 0.0);
    }

    void checkBendDirection()
    {
        const LfoPoint up[] { { 0.0f, -1.0f, 0.5f }, { 0.5f, 1.0f, 0.5f }, { 1.0f, -1.0f, 0.0f } };
        LfoShape shape;
        shape.setPoints (up, 3);
        // Positive bend bows upwards on screen whether the section rises or falls.
        const auto risingMid = shape.valueAt (0.25);
        const auto fallingMid = shape.valueAt (0.75);
        expect (risingMid > 0.0f && fallingMid > 0.0f, "positive bend bows upwards (rising and falling)", std::min (risingMid, fallingMid));
    }

    void checkSaveAndReopen()
    {
        auto drawings = makeDefaultLfoDrawings();
        drawings[3] = makeStartingShape (LfoStartingShape::square);
        drawings[1] = convertLegacyWave (LegacyLfoShape::ramp, 0.3f);

        juce::ValueTree state ("RubbishState");
        lfoShapeSerialiser::writeInto (state, drawings);
        const auto xml = state.toXmlString();
        auto reopened = juce::ValueTree::fromXml (xml);
        const auto restored = lfoShapeSerialiser::takeFrom (reopened);

        bool same = restored.has_value();
        for (size_t i = 0; same && i < drawings.size(); ++i)
            same = drawings[i].hasSamePointsAs ((*restored)[i]);

        expect (same, "all four drawings identical after save and reopen", 0.0);
        expect (reopened.getNumChildren() == 0, "drawings removed from the parameter tree after loading", reopened.getNumChildren());
    }

    juce::ValueTree makeParam (const juce::String& id, double value)
    {
        return juce::ValueTree ("PARAM", { { "id", id }, { "value", value } });
    }

    void checkOldProjectUpgrade()
    {
        // A version 2 project: bell 2 on Random wander, bell 3 on Ramp, shared Sync off.
        juce::ValueTree state ("RubbishState");
        state.appendChild (makeParam ("bell1Move", 40.0), nullptr);
        state.appendChild (makeParam ("bell2Shape", 3.0), nullptr);
        state.appendChild (makeParam ("bell3Shape", 2.0), nullptr);
        state.appendChild (makeParam ("twistSync", 0.0), nullptr);

        upgradeVersion2State (state);
        const auto drawings = upgradeLegacyLfoShapes (state);

        auto value = [&state] (const juce::String& id) { return static_cast<double> (state.getChildWithProperty ("id", id).getProperty ("value", -99.0)); };

        expect (drawings.has_value(), "version 2 project produces drawings", 0.0);
        expect (juce::exactlyEqual (value ("lfo2Mode"), 1.0), "Random wander becomes Random mode", value ("lfo2Mode"));
        expect (juce::exactlyEqual (value ("lfo1Mode"), 0.0) && juce::exactlyEqual (value ("lfo3Mode"), 0.0), "other LFOs stay in Draw mode", 0.0);
        expect (drawings.has_value() && worstDifference ((*drawings)[2], 2, 0.0) < 1.0e-5, "bell 3's Ramp becomes a Ramp up drawing", 0.0);
        expect (juce::exactlyEqual (value ("lfo1ToBell1Freq"), 40.0), "bell 1's Move becomes its ring amount", value ("lfo1ToBell1Freq"));
        expect (juce::exactlyEqual (value ("lfo4Sync"), -99.0), "LFO 4 left at its defaults", 0.0);
        expect (! state.getChildWithProperty ("id", "lfo2Shape").isValid(), "old Shape settings removed", 0.0);

        juce::ValueTree newer ("RubbishState");
        newer.appendChild (makeParam ("lfo1Mode", 0.0), nullptr);
        expect (! upgradeLegacyLfoShapes (newer).has_value(), "current projects left alone", 0.0);
    }

    void checkCrossfade()
    {
        Lfo lfo (1);
        lfo.prepare (48000.0);
        lfo.setModifiers ({}, 1.0);
        lfo.setDrawing (makeStartingShape (LfoStartingShape::rampUp));

        float previous = lfo.next (0.3);
        float biggestStep = 0.0f;

        for (int i = 1; i < 48000; ++i)
        {
            if (i == 12000)
            {
                auto square = makeStartingShape (LfoStartingShape::square);
                square.setRevision (99);
                lfo.setDrawing (square);
            }

            const auto phase = 0.3 + 1.0e-6 * i; // hold still in the cycle, so any jump comes from the change
            const auto value = lfo.next (phase);
            biggestStep = std::max (biggestStep, std::abs (value - previous));
            previous = value;
        }

        expect (biggestStep < 0.002f, "switching drawing mid-cycle: biggest step per sample", biggestStep);
        expect (std::abs (previous - 1.0f) < 0.001f, "and it arrives at the new shape", previous);
    }
}

namespace
{
    void checkDrawingEdits()
    {
        namespace edits = lfoShapeEdits;
        auto shape = makeStartingShape (LfoStartingShape::triangle); // 4 points

        const auto added = edits::addPoint (shape, edits::snapToGrid (0.53f, 8), 0.4f);
        expect (added.has_value() && shape.getNumPoints() == 5, "click adds a point", shape.getNumPoints());
        expect (added && juce::exactlyEqual (shape.getPoint (*added).x, 0.5f), "Grid 8 snaps x 0.53 to 0.5", added ? shape.getPoint (*added).x : -1.0f);

        edits::movePoint (shape, *added, 0.9f, 0.2f); // its right-hand neighbour is at 0.75
        expect (juce::exactlyEqual (shape.getPoint (*added).x, 0.75f), "a point can't be dragged past its neighbour", shape.getPoint (*added).x);

        edits::movePoint (shape, shape.getNumPoints() - 1, 0.3f, -0.6f);
        expect (juce::exactlyEqual (shape.getPoint (0).y, -0.6f) && juce::exactlyEqual (shape.getPoint (shape.getNumPoints() - 1).x, 1.0f),
                "dragging the last point moves the first with it, x stays at 1", shape.getPoint (0).y);

        edits::deletePoint (shape, 0);
        expect (shape.getNumPoints() == 5, "the first point can't be deleted", shape.getNumPoints());
        edits::deletePoint (shape, *added);
        expect (shape.getNumPoints() == 4, "double-click deletes a middle point", shape.getNumPoints());

        edits::setBend (shape, 1, 3.0f);
        expect (juce::exactlyEqual (shape.getPoint (1).bend, 1.0f), "bend is limited to +/-1", shape.getPoint (1).bend);

        const auto handle = edits::getBendHandlePosition (shape, 1);
        const auto found = edits::findBendHandle (shape, handle.x, handle.y, 0.02f, 0.05f);
        expect (found.has_value() && *found == 1, "clicking a section's middle finds its bend handle", found.value_or (-1));

        auto full = shape;
        for (int i = 0; i < 40; ++i)
            edits::addPoint (full, 0.01f * static_cast<float> (i + 1), 0.0f);
        expect (full.getNumPoints() == LfoShape::maxPoints, "never more than 32 points", full.getNumPoints());
    }

    void checkUndo()
    {
        LfoShapeStore store;
        const auto original = store.getShape (0);
        store.beginEdit (0);
        store.setShape (0, makeStartingShape (LfoStartingShape::square));
        store.loadStartingShape (0, LfoStartingShape::rampDown);
        store.undo (0);
        const auto afterOne = store.getShape (0).hasSamePointsAs (makeStartingShape (LfoStartingShape::square));
        store.undo (0);
        expect (afterOne && store.getShape (0).hasSamePointsAs (original) && ! store.canUndo (0), "Undo steps back one change at a time", 0.0);

        for (int i = 0; i < 30; ++i)
        {
            store.beginEdit (1);
            store.loadStartingShape (1, i % 2 == 0 ? LfoStartingShape::square : LfoStartingShape::triangle);
        }

        int steps = 0;
        while (store.canUndo (1)) { store.undo (1); ++steps; }
        expect (steps == LfoShapeStore::maxUndoSteps, "Undo keeps the last 20 changes", steps);
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;
    checkLegacyConversions();
    checkTidying();
    checkBendDirection();
    checkSaveAndReopen();
    checkOldProjectUpgrade();
    checkCrossfade();
    checkDrawingEdits();
    checkUndo();
    std::printf ("\n%s (%d failed)\n", failures == 0 ? "ALL PASSED" : "SOME FAILED", failures);
    return failures == 0 ? 0 : 1;
}
