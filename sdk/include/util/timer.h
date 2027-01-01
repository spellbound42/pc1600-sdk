/*-------------------------------------------------------------------------
;  util layer: tick counter on the 1/64 s timer
;  (c) spellbound
;
;  User interrupt 2 of the ROM (TR 3.4.1 p.59-60) counts sdkTicks up, 64 times
;  per second, for frame timing, blinking and timeouts. sdkTicks is 8 bit and
;  wraps: measure intervals as (UCHAR)(sdkTicks - start), up to 255 ticks.
;
;  Programs with a steady pace count their frames with sdkStartFrame and
;  sdkReadFrameTicks. The functions only answer, the program waits itself and
;  can use the rest of the frame, e.g. to poll the keys:
;
;    sdkStartFrame();
;    for (;;) {
;        ...                                             // draw
;        do {
;            ...                                         // poll the keys
;        } while (sdkReadFrameTicks() < FRAME_TICKS);
;        sdkStartFrame();
;        ...                                             // move
;    }
;
;  A late frame is not caught up: the next one begins with sdkStartFrame.
;
;  The handler is part of the program, the vector names it in bank 0: the code may lie
;  in the internal RAM (&C000-&FFFF) or in the first 16 KB of slot 1 (&8000-&BFFF),
;  not in slot 2. The ROM selects the bank before it calls the handler. Call
;  sdkStopTicks before the program returns to BASIC, otherwise the interrupt calls
;  into memory that BASIC reuses.
--------------------------------------------------------------------------*/

#ifndef __sdk_util_timer_included
#define __sdk_util_timer_included

#include "../types.h"

#define TICKS_PER_SECOND    64

extern volatile UCHAR sdkTicks;     // counts up while the ticks run, wraps

// Starts the ticks: keeps the vector of user interrupt 2 (USRINT2_BANK, USRINT2_ADDR) and
// USRINT2_MASK, sets the vector to the counter and USRINT2_ON. sdkTicks counts on from its value.
// Changes the vector and USRINT2_MASK until sdkStopTicks. Call it once before sdkStopTicks.
void sdkStartTicks(void);

// Stops the ticks: restores the vector and USRINT2_MASK that sdkStartTicks kept.
void sdkStopTicks(void);

// A frame begins now. Call it also after a pause, else the first frame counts as late.
void sdkStartFrame(void);

// Ticks since sdkStartFrame. Wraps after 255 ticks, about 4 s. Needs sdkStartTicks.
UCHAR sdkReadFrameTicks(void);

#endif
