#pragma once

#include <array>
#include <atomic>
#include <type_traits>

namespace rubbish
{
    /** Hands the latest copy of a value from one writer thread to one reader thread
        without locks or allocation (a "triple buffer"). The reader always gets a
        complete value: either the newest one or the one it had before.

        Exactly one thread may call write() and exactly one may call read(). */
    template <typename Value>
    class LatestValueExchange
    {
    public:
        static_assert (std::is_trivially_copyable_v<Value>, "Copied on the audio thread, so must be a plain value");

        void write (const Value& value) noexcept
        {
            buffers[static_cast<size_t> (writeIndex)] = value;
            const auto previous = middle.exchange (writeIndex | freshFlag, std::memory_order_acq_rel);
            writeIndex = previous & indexMask;
        }

        /** The newest value written so far (or a default Value before the first write). */
        const Value& read() noexcept
        {
            if ((middle.load (std::memory_order_relaxed) & freshFlag) != 0)
            {
                const auto previous = middle.exchange (readIndex, std::memory_order_acq_rel);
                readIndex = previous & indexMask;
            }

            return buffers[static_cast<size_t> (readIndex)];
        }

    private:
        static constexpr int indexMask = 3;
        static constexpr int freshFlag = 4;

        std::array<Value, 3> buffers {};
        std::atomic<int> middle { 1 };
        int writeIndex = 0; // used only by the writer
        int readIndex = 2;  // used only by the reader
    };
}
