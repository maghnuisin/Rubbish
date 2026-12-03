#include "CharacterBank.h"

namespace rubbish
{
    void CharacterBank::prepare (double sampleRate) noexcept
    {
        tape.prepare (sampleRate);
        console.prepare (sampleRate);
        tube.prepare (sampleRate);
        sineShaper.prepare (sampleRate);
        diode.prepare (sampleRate);
        rectifier.prepare (sampleRate);
    }

    void CharacterBank::reset() noexcept
    {
        for (int i = 0; i < numCharacters; ++i)
            reset (static_cast<Character> (i));
    }

    void CharacterBank::reset (Character character) noexcept
    {
        switch (character)
        {
            case Character::tape:       tape.reset(); break;
            case Character::console:    console.reset(); break;
            case Character::tube:       tube.reset(); break;
            case Character::sineShaper: sineShaper.reset(); break;
            case Character::diode:      diode.reset(); break;
            case Character::rectifier:  rectifier.reset(); break;
        }
    }

    void CharacterBank::setDrive (Character character, const DriveState& drive) noexcept
    {
        switch (character)
        {
            case Character::tape:       tape.setDrive (drive); break;
            case Character::console:    console.setDrive (drive); break;
            case Character::tube:       tube.setDrive (drive); break;
            case Character::sineShaper: sineShaper.setDrive (drive); break;
            case Character::diode:      diode.setDrive (drive); break;
            case Character::rectifier:  rectifier.setDrive (drive); break;
        }
    }

    float CharacterBank::process (Character character, float x) noexcept
    {
        switch (character)
        {
            case Character::tape:       return tape.process (x);
            case Character::console:    return console.process (x);
            case Character::tube:       return tube.process (x);
            case Character::sineShaper: return sineShaper.process (x);
            case Character::diode:      return diode.process (x);
            case Character::rectifier:  return rectifier.process (x);
        }

        return x;
    }
}
