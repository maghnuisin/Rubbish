#include "LfoShapeStore.h"

namespace rubbish
{
    LfoDrawings makeDefaultLfoDrawings() noexcept
    {
        LfoDrawings drawings;
        drawings.fill (makeStartingShape (LfoStartingShape::smooth));
        return drawings;
    }

    LfoShapeStore::LfoShapeStore()
    {
        const juce::ScopedLock sl (lock);
        const auto defaults = makeDefaultLfoDrawings();

        for (size_t lfo = 0; lfo < shapes.size(); ++lfo)
            publishLocked (lfo, defaults[lfo]);
    }

    size_t LfoShapeStore::checkedIndex (int lfoIndex) noexcept
    {
        jassert (lfoIndex >= 0 && lfoIndex < numLfos);
        return static_cast<size_t> (juce::jlimit (0, numLfos - 1, lfoIndex));
    }

    void LfoShapeStore::publishLocked (size_t lfo, const LfoShape& shape)
    {
        shapes[lfo] = shape;
        shapes[lfo].setRevision (nextRevision++);
        toAudio[lfo].write (shapes[lfo]);
    }

    LfoShape LfoShapeStore::getShape (int lfoIndex) const
    {
        const juce::ScopedLock sl (lock);
        return shapes[checkedIndex (lfoIndex)];
    }

    LfoDrawings LfoShapeStore::getAll() const
    {
        const juce::ScopedLock sl (lock);
        return shapes;
    }

    void LfoShapeStore::beginEdit (int lfoIndex)
    {
        const juce::ScopedLock sl (lock);
        auto& history = undoHistory[checkedIndex (lfoIndex)];
        history.push_back (shapes[checkedIndex (lfoIndex)]);

        if (history.size() > static_cast<size_t> (maxUndoSteps))
            history.erase (history.begin());
    }

    void LfoShapeStore::setShape (int lfoIndex, const LfoShape& shape)
    {
        {
            const juce::ScopedLock sl (lock);
            const auto lfo = checkedIndex (lfoIndex);

            if (shape.hasSamePointsAs (shapes[lfo]))
                return;

            publishLocked (lfo, shape);
        }

        sendChangeMessage();
    }

    void LfoShapeStore::loadStartingShape (int lfoIndex, LfoStartingShape startingShape)
    {
        beginEdit (lfoIndex);
        setShape (lfoIndex, makeStartingShape (startingShape));
    }

    bool LfoShapeStore::canUndo (int lfoIndex) const
    {
        const juce::ScopedLock sl (lock);
        return ! undoHistory[checkedIndex (lfoIndex)].empty();
    }

    void LfoShapeStore::undo (int lfoIndex)
    {
        {
            const juce::ScopedLock sl (lock);
            auto& history = undoHistory[checkedIndex (lfoIndex)];

            if (history.empty())
                return;

            publishLocked (checkedIndex (lfoIndex), history.back());
            history.pop_back();
        }

        sendChangeMessage();
    }

    void LfoShapeStore::restoreAll (const LfoDrawings& drawings)
    {
        {
            const juce::ScopedLock sl (lock);

            for (size_t lfo = 0; lfo < shapes.size(); ++lfo)
            {
                publishLocked (lfo, drawings[lfo]);
                undoHistory[lfo].clear();
            }
        }

        sendChangeMessage();
    }

    const LfoShape& LfoShapeStore::readForAudio (int lfoIndex) noexcept
    {
        return toAudio[checkedIndex (lfoIndex)].read();
    }
}
