#pragma once

#include "ConsoleModel.h"
#include "DiodeModel.h"
#include "RectifierModel.h"
#include "SineShaperModel.h"
#include "TapeModel.h"
#include "TubeModel.h"

namespace rubbish
{
    /** One channel's set of Character models. Each model keeps its own memory (envelopes,
        filter and circuit state), so every channel needs its own bank. */
    class CharacterBank
    {
    public:
        void prepare (double sampleRate) noexcept;
        void reset() noexcept;
        void reset (Character character) noexcept;
        void setDrive (Character character, const DriveState& drive) noexcept;
        float process (Character character, float x) noexcept;

    private:
        TapeModel tape;
        ConsoleModel console;
        TubeModel tube;
        SineShaperModel sineShaper;
        DiodeModel diode;
        RectifierModel rectifier;
    };
}
