/*-------------------------------------------------------------------------
;  ROM layer: keyboard
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __sdk_keyboard_included
#define __sdk_keyboard_included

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

// Keys in the matrix, for KEYSTRB: strobe and bit as two values, e.g. for the fields of a table.
// Named as the key codes KEY_. Unlike KEYDIRECT, KEYSTRB sees several keys at once.
// [ROM] From the key code table #6,&94FB, which starts with the ON key, then strobes 8 to 0.
#define KEYMTX_0           2, 0x80
#define KEYMTX_1           2, 0x01
#define KEYMTX_2           0, 0x01
#define KEYMTX_3           7, 0x01
#define KEYMTX_4           2, 0x02
#define KEYMTX_5           0, 0x02
#define KEYMTX_6           7, 0x02
#define KEYMTX_7           2, 0x04
#define KEYMTX_8           0, 0x04
#define KEYMTX_9           7, 0x04
#define KEYMTX_A           6, 0x08
#define KEYMTX_B           7, 0x40
#define KEYMTX_C           4, 0x40
#define KEYMTX_D           4, 0x08
#define KEYMTX_E           4, 0x20
#define KEYMTX_F           5, 0x08
#define KEYMTX_G           7, 0x08
#define KEYMTX_H           0, 0x08
#define KEYMTX_I           3, 0x20
#define KEYMTX_J           2, 0x08
#define KEYMTX_K           3, 0x08
#define KEYMTX_L           3, 0x02
#define KEYMTX_M           2, 0x40
#define KEYMTX_N           0, 0x40
#define KEYMTX_O           3, 0x04
#define KEYMTX_P           5, 0x04
#define KEYMTX_Q           6, 0x20
#define KEYMTX_R           5, 0x20
#define KEYMTX_S           1, 0x08
#define KEYMTX_T           7, 0x20
#define KEYMTX_U           2, 0x20
#define KEYMTX_V           5, 0x40
#define KEYMTX_W           1, 0x20
#define KEYMTX_X           1, 0x40
#define KEYMTX_Y           0, 0x20
#define KEYMTX_Z           6, 0x40
#define KEYMTX_DOT         1, 0x01
#define KEYMTX_PLUS        4, 0x01
#define KEYMTX_MINUS       1, 0x02
#define KEYMTX_MULT        4, 0x02
#define KEYMTX_DIV         4, 0x04
#define KEYMTX_EQU         5, 0x01
#define KEYMTX_LBRKT       3, 0x40
#define KEYMTX_RBRKT       3, 0x01
#define KEYMTX_SPACE       5, 0x80
#define KEYMTX_ENTER       3, 0x80
#define KEYMTX_LEFT        5, 0x02
#define KEYMTX_RIGHT       6, 0x01
#define KEYMTX_UP          0, 0x80
#define KEYMTX_DOWN        7, 0x80
#define KEYMTX_UPDN        1, 0x80         // up/down arrow key
#define KEYMTX_F1          1, 0x10
#define KEYMTX_F2          4, 0x10
#define KEYMTX_F3          5, 0x10
#define KEYMTX_F4          7, 0x10
#define KEYMTX_F5          2, 0x10
#define KEYMTX_F6          3, 0x10
#define KEYMTX_BS          8, 0x08
#define KEYMTX_CL          6, 0x04
#define KEYMTX_MODE        6, 0x02
#define KEYMTX_DEF         6, 0x10
#define KEYMTX_RCL         4, 0x80
#define KEYMTX_SHIFT       0, 0x10
#define KEYMTX_SML         6, 0x80
#define KEYMTX_KBII        8, 0x04
#define KEYMTX_CTRL        8, 0x02
#define KEYMTX_OFF         1, 0x04         // pressing it turns the computer off as usual
#define KEYMTX_BREAK       8, 0x01         // the ON key, also together with other keys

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
