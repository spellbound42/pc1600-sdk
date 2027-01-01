/*-------------------------------------------------------------------------
;  SDK test suite: stub of engine2d/breakable
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../game.h"
#include "engine2d/breakable.h"

Breakable breaks[2];                        // set by the test
const SoundPart sound[] = {SOUND_TONE(20, 1000, 1000, 5, 1000), SOUND_END};

// args: index of the object
void call_sdkBreakObject(void)    { sdkBreakObject(&objects[ARG_BYTE(0)]); }
// args: indices of the objects
void call_sdkBreakBoth(void)      { sdkBreakBoth(&objects[ARG_BYTE(0)], &objects[ARG_BYTE(1)]); }
void call_sdkSetRandomSeed(void)  { sdkSetRandomSeed(ARG_WORD(0)); }
// args: rank
void call_startSound(void)        { sdkStartEventSound(sound, ARG_BYTE(0)); }

void main(void) {
    agentRun();
}
