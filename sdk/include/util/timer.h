/*-------------------------------------------------------------------------
;  util layer: tick counter on the 1/64 s timer
;  (c) spellbound
;
;  User interrupt 2 of the ROM (TR 3.4.1 p.59-60) counts sdkTicks up, 64 times
;  per second, for frame timing, blinking and timeouts. sdkTicks is 8 bit and
;  wraps: measure intervals as (UCHAR)(sdkTicks - start), up to 255 ticks.
;
;  The handler is part of the program: the vector uses bank 0 with USRINT_ACTIVE,
;  so the code must lie in page 3 (&C000-&FFFF). Call sdkStopTicks before the
;  program returns to BASIC, otherwise the interrupt calls into memory that
;  BASIC reuses.
--------------------------------------------------------------------------*/

#ifndef __pc1600_util_timer_included
#define __pc1600_util_timer_included

#include "../types.h"

#define TICKS_PER_SECOND    64

extern volatile UCHAR sdkTicks;     // counts up while the ticks run, wraps

// Starts the ticks: keeps the vector of user interrupt 2 (USRINT2_BANK, USRINT2_ADDR) and
// USRINT2_MASK, sets the vector to the counter and USRINT2_ON. sdkTicks counts on from its value.
// Changes the vector and USRINT2_MASK until sdkStopTicks. Call it once before sdkStopTicks.
void sdkStartTicks(void);

// Stops the ticks: restores the vector and USRINT2_MASK that sdkStartTicks kept.
void sdkStopTicks(void);

#endif
