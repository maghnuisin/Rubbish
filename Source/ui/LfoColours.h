#pragma once

#include "TwistColours.h"

namespace rubbish
{
    /** LFOs 1-3 share their bell's colour; LFO 4 (free, not tied to a bell) is white. */
    inline juce::Colour getLfoColour (int lfoIndex)
    {
        if (lfoIndex >= 0 && lfoIndex < 3)
            return getTwistBellColour (lfoIndex);

        return juce::Colour (0xffe8e8e8);
    }
}
