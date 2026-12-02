#include "LfoShapeSerialiser.h"

namespace rubbish::lfoShapeSerialiser
{
    namespace
    {
        const juce::Identifier shapesType { "LFO_SHAPES" };
        const juce::Identifier lfoType { "LFO" };
        const juce::Identifier pointType { "POINT" };
        const juce::Identifier xProperty { "x" };
        const juce::Identifier yProperty { "y" };
        const juce::Identifier bendProperty { "bend" };

        LfoShape fromTree (const juce::ValueTree& lfoTree)
        {
            std::array<LfoPoint, LfoShape::maxPoints> points {};
            const auto count = juce::jmin (lfoTree.getNumChildren(), LfoShape::maxPoints);

            for (int i = 0; i < count; ++i)
            {
                const auto point = lfoTree.getChild (i);
                points[static_cast<size_t> (i)] = { static_cast<float> (point.getProperty (xProperty, 0.0)),
                                                    static_cast<float> (point.getProperty (yProperty, 0.0)),
                                                    static_cast<float> (point.getProperty (bendProperty, 0.0)) };
            }

            if (count < LfoShape::minPoints)
                return makeStartingShape (LfoStartingShape::smooth); // damaged or empty: fall back to the default

            LfoShape shape;
            shape.setPoints (points.data(), count);
            return shape;
        }
    }

    juce::ValueTree toTree (const LfoShape& shape)
    {
        juce::ValueTree lfoTree (lfoType);

        for (int i = 0; i < shape.getNumPoints(); ++i)
        {
            const auto& p = shape.getPoint (i);
            lfoTree.appendChild (juce::ValueTree (pointType, { { xProperty, p.x }, { yProperty, p.y }, { bendProperty, p.bend } }),
                                 nullptr);
        }

        return lfoTree;
    }

    void writeInto (juce::ValueTree& state, const LfoDrawings& drawings)
    {
        state.removeChild (state.getChildWithName (shapesType), nullptr);
        juce::ValueTree shapesTree (shapesType);

        for (const auto& drawing : drawings)
            shapesTree.appendChild (toTree (drawing), nullptr);

        state.appendChild (shapesTree, nullptr);
    }

    std::optional<LfoDrawings> takeFrom (juce::ValueTree& state)
    {
        const auto shapesTree = state.getChildWithName (shapesType);

        if (! shapesTree.isValid())
            return std::nullopt;

        LfoDrawings drawings;

        for (size_t lfo = 0; lfo < drawings.size(); ++lfo)
        {
            const auto lfoTree = shapesTree.getChild (static_cast<int> (lfo));
            drawings[lfo] = lfoTree.isValid() ? fromTree (lfoTree) : makeStartingShape (LfoStartingShape::smooth);
        }

        state.removeChild (shapesTree, nullptr);
        return drawings;
    }
}
