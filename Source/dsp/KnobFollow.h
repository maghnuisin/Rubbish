#pragma once

namespace rubbish
{
    /** How quickly a DSP block follows a knob setting it is handed.

        Knob smoothing (50 ms, so moving a knob never zips) and LFO movement are both
        done once, in KnobModulator, which hands every block a fresh value every 32
        samples. Blocks only need to join those small steps, so they follow quickly;
        a longer glide here would blur fast LFOs. */
    inline constexpr double knobFollowSeconds = 0.002;
}
