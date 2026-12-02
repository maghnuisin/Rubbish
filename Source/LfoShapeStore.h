#pragma once

#include "Parameters.h"
#include "dsp/LatestValueExchange.h"
#include "dsp/LfoShape.h"
#include "dsp/LfoStartingShapes.h"

#include <juce_events/juce_events.h>

#include <array>
#include <vector>

namespace rubbish
{
    using LfoDrawings = std::array<LfoShape, numLfos>;

    /** Every LFO as Smooth: a new instance, or a project saved before LFOs existed. */
    LfoDrawings makeDefaultLfoDrawings() noexcept;

    /** Owns the four drawn LFO shapes and each one's undo history, and hands the
        latest drawing to the audio thread lock-free.

        Drawn shapes aren't DAW parameters (prd.md: they aren't automatable), so this
        is an exception to "the window and audio talk only through parameters", like
        TwistDisplaySource; raised with the owner on 2026-12-02. The window edits through it; the
        audio thread only calls readForAudio(). Broadcasts a change whenever a drawing
        changes, so the displays can redraw. */
    class LfoShapeStore final : public juce::ChangeBroadcaster
    {
    public:
        static constexpr int maxUndoSteps = 20;

        /** Every LFO starts as Smooth. */
        LfoShapeStore();

        LfoShape getShape (int lfoIndex) const;
        LfoDrawings getAll() const;

        /** Call once at the start of each edit (a click, a whole drag, loading a
            starting shape) so Undo steps back over the edit in one go. */
        void beginEdit (int lfoIndex);

        /** Replaces a drawing during an edit. */
        void setShape (int lfoIndex, const LfoShape& shape);

        void loadStartingShape (int lfoIndex, LfoStartingShape startingShape);

        bool canUndo (int lfoIndex) const;
        void undo (int lfoIndex);

        /** Replaces every drawing when a project opens. Clears the undo histories. */
        void restoreAll (const LfoDrawings& drawings);

        /** Audio thread only: the newest drawing. Never blocks or allocates. */
        const LfoShape& readForAudio (int lfoIndex) noexcept;

    private:
        static size_t checkedIndex (int lfoIndex) noexcept;
        void publishLocked (size_t lfo, const LfoShape& shape);

        juce::CriticalSection lock; // between the window and project loading/saving; never the audio thread
        LfoDrawings shapes;
        std::array<std::vector<LfoShape>, numLfos> undoHistory;
        std::array<LatestValueExchange<LfoShape>, numLfos> toAudio;
        juce::uint32 nextRevision = 1;
    };
}
