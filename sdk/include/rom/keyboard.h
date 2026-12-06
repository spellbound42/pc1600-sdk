/*-------------------------------------------------------------------------
;  ROM layer: keyboard
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __pc1600_keyboard_included
#define __pc1600_keyboard_included

#include "../types.h"

// Waits for typed input from the key buffer. Result KEY_NONE = timeout (TR 3.2.1 p.31).
// [RESOLVED] [ROM] #6,9296: KEY_NONE comes from the ALARM$ interrupt (alarm 2, its default handler
// #0,0FC3 sets b4 of &F07A), not from a timeout. After about 10 minutes the auto power-off turns
// the computer off; after ON, KEYGET keeps waiting.
UCHAR KEYGET(void);

// As KEYGET, no wait. Result KEY_NONE = key buffer empty.
UCHAR KEYGETR(void);

// First code of the key buffer, the buffer stays unchanged. KEY_NONE = key buffer empty.
UCHAR KEYGETND(void);

// Key down right now, KEY_NONE = none. Clears the key buffer.
UCHAR KEYDIRECT(void);

// TRUE = BREAK latch set. The latch stays set, the key buffer is cleared.
BOOL BREAKCHK(void);

// Clears the BREAK latch, the OFF flag (b0 of &F07C) and the key buffer. Takes about 20 ms.
void BREAKRESET(void);

// Clears the key buffer, then loads aCount codes (1-63) from aData. aCount = 0 only clears.
void KBUFSET(UCHAR aCount, const BYTE *aData);

// Cursor up or down pressed: CURUD_ bits, 0 = none.
UCHAR CURUDCHK(void);

#define CURUD_DOWN      0x80    // CURUDCHK: cursor down
#define CURUD_UP        0x40    // CURUDCHK: cursor up

// Reads one row of the key matrix, aStrobe 0-8. Result bits 0 = pressed. For strobe 8
// the bits are shifted left by one, b0 is the ON key.
UCHAR KEYSTRB(UCHAR aStrobe);

#define KEYAUX_MAIN     0x00    // KEYAUX source: main keyboard
#define KEYAUX_RS232C   0x02    // KEYAUX source: RS-232C

// Input source of KEYGET, KEYGETR and KEYDIRECT. TRUE = success, FALSE = parameter error.
// [ROM] #6,941E: b0 sub-CPU (&F07B b0), b1 RS-232C (&F07B b3), else main keyboard. FALSE comes
// only from the sub-CPU path (#6,A798), other values are no error.
BOOL KEYAUX(UCHAR aSource);

// [SH] Bits of KEYSTATSET and KEYSTATREAD, SH B6 p.23. SDK names.
#define KEYSTAT_CLICK       0x01    // b0 key click
#define KEYSTAT_REPEAT_MOST 0x02    // b1 repeat for most keys
#define KEYSTAT_REPEAT_ALL  0x04    // b2 repeat for all keys
#define KEYSTAT_1           0x08    // b3 KEYSTAT 1, read only
#define KEYSTAT_2           0x10    // b4 KEYSTAT 2, read only
#define KEYSTAT_WRITABLE    0x07    // bits KEYSTATSET takes

// [SH] Key state KEYSTAT_..., KEYSTATSET takes KEYSTAT_WRITABLE only.
void KEYSTATSET(UCHAR aStat);
UCHAR KEYSTATREAD(void);

// TRUE = OFF key pressed.
BOOL OFFCHK(void);

// [SH] Sets the standard key tables.
void KEYNORM(void);

#endif
