#pragma once

#include <array>
#include <atomic>

namespace rubbish
{
    /** Read-only path from audio to window for the LFO displays: where each LFO is
        in its cycle right now (0..1), for the moving dot. Lock-free, so it is safe in
        processBlock(). Same owner-approved exception as TwistDisplaySource. */
    class LfoDisplaySource
    {
    public:
        static constexpr int numLfos = 4;

        void publishPhase (int lfoIndex, float phase) noexcept
        {
            if (lfoIndex >= 0 && lfoIndex < numLfos)
                phases[static_cast<size_t> (lfoIndex)].store (phase, std::memory_order_relaxed);
        }

        float getPhase (int lfoIndex) const noexcept
        {
            if (lfoIndex < 0 || lfoIndex >= numLfos)
                return 0.0f;

            return phases[static_cast<size_t> (lfoIndex)].load (std::memory_order_relaxed);
        }

    private:
        std::array<std::atomic<float>, numLfos> phases {};
    };
}
