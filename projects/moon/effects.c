/*-------------------------------------------------------------------------
;  The sound effects of MOON ROVER
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "effects.h"

const SoundPart effectCrash[] = {
    SOUND_NOISE(25, 6000, 2500, 5, 6000),
    SOUND_NOISE(30, 2500, 2000, 14, 1450),
    SOUND_END
};
const SoundPart effectDrifter[] = {SOUND_NOISE(40, 6000, 900, 1, 6000), SOUND_END};
const SoundPart effectJump[] = {SOUND_TONE(28, 500, 1800, 1, 500), SOUND_END};
const SoundPart effectJet[] = {SOUND_NOISE(8, 11000, 6000, 8, 11000), SOUND_END};
const SoundPart effectShot[] = {SOUND_TONE(14, 3500, 1000, 1, 3500), SOUND_END};
