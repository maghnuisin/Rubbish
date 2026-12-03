#pragma once

namespace rubbish
{
    /** The distortion flavours. Order matches the Character parameter choices. */
    enum class Character
    {
        tape = 0,
        console,
        tube,
        sineShaper,
        diode,
        rectifier
    };

    constexpr int numCharacters = 6;

    /** Where Drive and Push currently sit. */
    struct DriveState
    {
        float driveDb = 0.0f;  // the Drive knob, 0..36 dB
        float totalDb = 0.0f;  // Drive plus Push's extra gain (already applied to the signal)
        float push = 0.0f;     // 0 = off, 1 = on (glides between when switched)
    };

    constexpr float maxDriveDb = 36.0f;

    /** Drive as 0..1 of its range, for settings that move across the knob's travel. */
    inline float driveFraction (const DriveState& drive) noexcept
    {
        const auto fraction = drive.driveDb / maxDriveDb;
        return fraction < 0.0f ? 0.0f : (fraction > 1.0f ? 1.0f : fraction);
    }
}
