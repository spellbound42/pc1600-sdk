/*-------------------------------------------------------------------------
;  SDK test suite: stub of util/sound
;  (c) spellbound
--------------------------------------------------------------------------*/

#include <stddef.h>
#include "../../agent/agent.h"

// The effects, by their index in effects and in EFFECTS of the test
const SoundPart tone500[]   = { SOUND_TONE(100, 500, 500, 1, 500), SOUND_END };
const SoundPart tone1000[]  = { SOUND_TONE(100, 1000, 1000, 1, 1000), SOUND_END };
const SoundPart tone4000[]  = { SOUND_TONE(30, 4000, 4000, 1, 4000), SOUND_END };
const SoundPart glide[]     = { SOUND_TONE(100, 500, 1500, 1, 500), SOUND_END };
const SoundPart hiss[]      = { SOUND_NOISE(40, 5000, 5000, 1, 5000), SOUND_END };
const SoundPart falling[]   = { SOUND_TONE(20, 2000, 2000, 5, 1000), SOUND_END };
const SoundPart rising[]    = { SOUND_TONE(20, 1000, 1000, 5, 2000), SOUND_END };
const SoundPart twoParts[]  = { SOUND_TONE(20, 1000, 1000, 2, 1000), SOUND_TONE(20, 2000, 2000, 3, 2000), SOUND_END };
const SoundPart empty[]     = { SOUND_END };
const SoundPart engine[]    = { SOUND_TONE(20, 500, 500, 1, 500), SOUND_TONE(20, 1000, 1000, 1, 1000), SOUND_END };

static const SoundPart *const effects[] = {
    tone500, tone1000, tone4000, glide, hiss, falling, rising, twoParts, empty, engine, NULL
};

// args[0]: index of the effect, args[1]: rank
void call_sdkStartEventSound(void)    { sdkStartEventSound(effects[ARG_BYTE(0)], ARG_BYTE(1)); }
void call_sdkSetBackgroundSound(void) { sdkSetBackgroundSound(effects[ARG_BYTE(0)]); }
void call_sdkPlaySoundFrame(void)     { sdkPlaySoundFrame(); }
void call_sdkStopSounds(void)         { sdkStopSounds(); }
void call_sdkPlaySound(void)          { sdkPlaySound(effects[ARG_BYTE(0)]); }

// checks
void call_BONOFF(void)                { BONOFF(ARG_BYTE(0)); }
void call_sdkStartTicks(void)         { sdkStartTicks(); }

void main(void) {
    agentRun();
}
