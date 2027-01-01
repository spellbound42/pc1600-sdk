/*-------------------------------------------------------------------------
;  game layer: the end of a frame
;  (c) spellbound
;
;  A game with a steady pace draws its picture, and what is left of the frame
;  belongs to the sound and the controls:
;
;    sdkStartTicks();
;    sdkStartControls(keys);
;    sdkStartFrame();
;    for (;;) {
;        sdkClearControls();
;        ...                                 // draw
;        sdkFinishFrame(FRAME_TICKS);
;        ...                                 // rules, with sdkControlsHeld and sdkControlsDown
;    }
;
;  After a pause or a page of text call sdkStartControls and sdkStartFrame again.
;  A game that needs another order puts it together itself, see util/timer.
--------------------------------------------------------------------------*/

#ifndef __sdk_game_frame_included
#define __sdk_game_frame_included

#include "../types.h"

// Plays the next piece of the sound and polls the controls, before the sound and then until the frame has
// lasted aTicks ticks. Then the next frame begins. A late frame gets its sound and two polls and is not caught up.
// Polls with sdkPollControlsFull, so all buttons of the gamepad count.
// Needs sdkStartTicks and sdkStartControls.
void sdkFinishFrame(UCHAR aTicks);

#endif
