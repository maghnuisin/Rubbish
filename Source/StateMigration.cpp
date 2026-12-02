#include "StateMigration.h"
#include "LegacyLfoWaves.h"
#include "Parameters.h"

namespace rubbish
{
    namespace
    {
        const juce::Identifier paramType { "PARAM" };
        const juce::Identifier idProperty { "id" };
        const juce::Identifier valueProperty { "value" };

        juce::ValueTree findParam (const juce::ValueTree& state, const juce::String& id)
        {
            return state.getChildWithProperty (idProperty, id);
        }

        void setParam (juce::ValueTree& state, const juce::String& id, const juce::var& value)
        {
            auto param = findParam (state, id);

            if (! param.isValid())
            {
                param = juce::ValueTree (paramType);
                param.setProperty (idProperty, id, nullptr);
                state.appendChild (param, nullptr);
            }

            param.setProperty (valueProperty, value, nullptr);
        }

        // Copies an old setting to its new home (if it was saved) and removes the old one.
        void moveParam (juce::ValueTree& state, const juce::String& oldId, const juce::String& newId)
        {
            const auto oldParam = findParam (state, oldId);

            if (! oldParam.isValid())
                return;

            setParam (state, newId, oldParam.getProperty (valueProperty));
            state.removeChild (oldParam, nullptr);
        }

        // The Shape and Curve settings LFOs 1-3 had before drawn shapes, e.g. "lfo1Shape".
        juce::String legacyShapeID (int lfoIndex) { return "lfo" + juce::String (lfoIndex + 1) + "Shape"; }
        juce::String legacyCurveID (int lfoIndex) { return "lfo" + juce::String (lfoIndex + 1) + "Curve"; }

        bool isVersion2State (const juce::ValueTree& state)
        {
            return findParam (state, "bell1Move").isValid() && ! findParam (state, getLfoIDs (0).sync).isValid();
        }

        void copySharedSync (juce::ValueTree& state)
        {
            const auto oldSync = findParam (state, "twistSync");

            if (! oldSync.isValid())
                return;

            for (int lfo = 0; lfo < numTwistBells; ++lfo) // LFO 4 is new and keeps its defaults
                setParam (state, getLfoIDs (lfo).sync, oldSync.getProperty (valueProperty));

            state.removeChild (oldSync, nullptr);
        }
    }

    namespace
    {
        const juce::Identifier characterChoicesProperty { "characterChoices" };

        // Saved Character lists, oldest first. A project saved without the tag is list 1.
        // 1 = Tape / Console / Tube / Synth (versions 1-2)
        // 2 = Tape / Tube / Heavy / Edge / Grit (the Decapitator study, Nov 2026)
        // 3 = Tape / Console / Tube / Sine Shaper / Diode (current)
        constexpr int currentCharacterChoices = 3;

        constexpr int tape = 0, console = 1, tube = 2, diode = 4;

        int characterIndexFromList1 (int oldIndex)
        {
            constexpr int oldToNew[] { tape, console, tube, diode }; // Synth's hard knee -> Diode
            return juce::isPositiveAndBelow (oldIndex, 4) ? oldToNew[oldIndex] : tape;
        }

        int characterIndexFromList2 (int oldIndex)
        {
            constexpr int oldToNew[] { tape, tube, tube, console, tube }; // Heavy, Grit -> Tube; Edge -> Console
            return juce::isPositiveAndBelow (oldIndex, 5) ? oldToNew[oldIndex] : tape;
        }

        int newCharacterIndex (int savedList, int oldIndex)
        {
            return savedList <= 1 ? characterIndexFromList1 (oldIndex) : characterIndexFromList2 (oldIndex);
        }
    }

    void markCurrentCharacterChoices (juce::ValueTree& state)
    {
        state.setProperty (characterChoicesProperty, currentCharacterChoices, nullptr);
    }

    void upgradeCharacterChoices (juce::ValueTree& state)
    {
        const auto savedList = static_cast<int> (state.getProperty (characterChoicesProperty, 1));

        if (savedList >= currentCharacterChoices)
            return;

        if (auto character = findParam (state, ParamIDs::character); character.isValid())
        {
            const auto oldIndex = juce::roundToInt (static_cast<float> (character.getProperty (valueProperty)));
            character.setProperty (valueProperty, newCharacterIndex (savedList, oldIndex), nullptr);
        }

        markCurrentCharacterChoices (state);
    }

    void upgradeVersion2State (juce::ValueTree& state)
    {
        if (! isVersion2State (state))
            return;

        for (int bell = 0; bell < numTwistBells; ++bell)
        {
            const auto oldPrefix = "bell" + juce::String (bell + 1);
            const auto lfo = getLfoIDs (bell);

            moveParam (state, oldPrefix + "Shape", legacyShapeID (bell));
            moveParam (state, oldPrefix + "SpeedSync", lfo.speedSync);
            moveParam (state, oldPrefix + "SpeedFree", lfo.speedFree);
            moveParam (state, oldPrefix + "Start", lfo.start);
            moveParam (state, oldPrefix + "Move", getModAmountID (bell, bellFreqTarget (bell)));
        }

        copySharedSync (state);
    }
}

namespace rubbish
{
    namespace
    {
        float takeLegacyValue (juce::ValueTree& state, const juce::String& id, float fallback)
        {
            const auto param = findParam (state, id);

            if (! param.isValid())
                return fallback;

            const auto value = static_cast<float> (param.getProperty (valueProperty, fallback));
            state.removeChild (param, nullptr);
            return value;
        }
    }

    std::optional<LfoDrawings> upgradeLegacyLfoShapes (juce::ValueTree& state)
    {
        constexpr int legacyLfoCount = 3;

        bool anyLegacy = false;

        for (int lfo = 0; lfo < legacyLfoCount; ++lfo)
            anyLegacy = anyLegacy || findParam (state, legacyShapeID (lfo)).isValid() || findParam (state, legacyCurveID (lfo)).isValid();

        if (! anyLegacy)
            return std::nullopt;

        LfoDrawings drawings;

        for (int lfo = 0; lfo < numLfos; ++lfo)
            drawings[static_cast<size_t> (lfo)] = convertLegacyWave (LegacyLfoShape::smooth, 0.0f);

        for (int lfo = 0; lfo < legacyLfoCount; ++lfo)
        {
            const auto shapeIndex = juce::jlimit (0, 3, juce::roundToInt (takeLegacyValue (state, legacyShapeID (lfo), 0.0f)));
            const auto shape = static_cast<LegacyLfoShape> (shapeIndex);
            const auto curve = takeLegacyValue (state, legacyCurveID (lfo), 0.0f) * 0.01f; // percent to -1..+1

            drawings[static_cast<size_t> (lfo)] = convertLegacyWave (shape, curve);
            setParam (state, getLfoIDs (lfo).mode, shape == LegacyLfoShape::randomWander ? 1 : 0);
        }

        return drawings;
    }
}
