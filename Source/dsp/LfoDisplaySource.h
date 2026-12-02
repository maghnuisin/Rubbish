#pragma once

#include <array>
#include <atomic>

namespace rubbish
{
    /** Read-only path from audio to window for the LFO displays: where each LFO is
        in its cycle right now (0..1), for the moving dot. Lock-free, so it is safe in
        processBlock(). Same exception to "parameters only" as TwistDisplaySource.
        Also carries each LFO's latest output, so Random mode can be shown. */
    class LfoDisplaySource
    {
    public:
        static constexpr int numLfos = 4;

        void publishPhase (int lfoIndex, float phase) noexcept
        {
            if (lfoIndex >= 0 && lfoIndex < numLfos)
                phases[static_cast<size_t> (lfoIndex)].store (phase, std::memory_order_relaxed);
        }

        void publishValue (int lfoIndex, float value) noexcept
        {
            if (lfoIndex >= 0 && lfoIndex < numLfos)
                values[static_cast<size_t> (lfoIndex)].store (value, std::memory_order_relaxed);
        }

        float getValue (int lfoIndex) const noexcept
        {
            if (lfoIndex < 0 || lfoIndex >= numLfos)
                return 0.0f;

            return values[static_cast<size_t> (lfoIndex)].load (std::memory_order_relaxed);
        }

        float getPhase (int lfoIndex) const noexcept
        {
            if (lfoIndex < 0 || lfoIndex >= numLfos)
                return 0.0f;

            return phases[static_cast<size_t> (lfoIndex)].load (std::memory_order_relaxed);
        }

    private:
        std::array<std::atomic<float>, numLfos> phases {};
        std::array<std::atomic<float>, numLfos> values {};
    };
}
