/*-------------------------------------------------------------------------
;  SDK test suite: stub of game/frame
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

// sdkControlsHeld, sdkControlsDown and sdkTicks are read and set by their address

static const KeyToControl keys[] = {
    { KEYMTX_4,     CTL_LEFT  },
    { KEYMTX_SPACE, CTL_SOUTH },
    { 0 }
};

static const SoundPart twoPieces[] = { SOUND_TONE(60, 1000, 1000, 2, 1000), SOUND_END };

// args[0]: ticks
void call_sdkFinishFrame(void)      { sdkFinishFrame(ARG_BYTE(0)); }

// the program around it
void call_sdkStartTicks(void)       { sdkStartTicks(); }
void call_sdkStartFrame(void)       { sdkStartFrame(); }
void call_sdkReadFrameTicks(void)   { RET_BYTE(sdkReadFrameTicks()); }
void call_sdkStartControls(void)    { sdkStartControls(keys); }
void call_sdkClearControls(void)    { sdkClearControls(); }
void call_startSound(void)          { sdkStartEventSound(twoPieces, 1); }

void main(void) {
    agentRun();
}
