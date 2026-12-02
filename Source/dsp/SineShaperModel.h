#pragma once

#include "Character.h"

namespace rubbish
{
    /** Sine Shaper (wavefolder): the signal is pushed round a sine, so instead of
        flattening at a ceiling the loudest parts fold back down. Gentle warmth at Drive 0,
        a first fold by mid-Drive, two folds each side at full Drive; Push folds further.
        Folding makes very high harmonics, so on top of the oversampling it uses first-order
        antiderivative antialiasing (Parker et al., DAFx-16; Bilbao et al. 2017).
        Folding left and right separately is deliberate: it makes the sound wide. */
    class SineShaperModel
    {
    public:
        void prepare (double sampleRate) noexcept;
        void reset() noexcept;
        void setDrive (const DriveState& drive) noexcept;
        float process (float x) noexcept;

    private:
        // Drive's 36 dB is mapped onto a gentler 21 dB of fold depth, starting at 11 dB:
        // the range the owner chose by ear on the test bench. Push adds 6 dB more folding
        // (not its full 20 dB, which would fold so fast it can't be kept free of aliasing).
        static constexpr float foldDepthAtZeroDb = 11.0f;
        static constexpr float foldDepthRatio = 21.0f / 36.0f;
        static constexpr float foldDepthFromPushDb = 6.0f;

        float foldGain = 1.0f;
        double previousPhase = 0.0;
    };
}
