/*-------------------------------------------------------------------------
;  ROM layer: graphics
;  (c) spellbound
;
;  Dots, lines, boxes, graphics cursor and graphic print (TR 3.1.1 p.19-26).
;  See docs/curated/iocs-display.md. Coordinates are 16 bit signed, visible
;  dots are X 0-155, Y 0-31, X 156-239 is LCD RAM that is not visible.
;  Operations aOp as DTOP_... of sysram.h. The wrappers write the parameters
;  to X1POS..LINPTN, as the ROM reads them there.
--------------------------------------------------------------------------*/

#ifndef __pc1600_graphics_included
#define __pc1600_graphics_included

#include "../types.h"

// Sets, resets or inverts the dot (x,y).
// [RESOLVED] TR p.19 reads the operation from DOTSOP, SH B5 p.20 from A. [ROM] #6,8D4E stores A
// in DOTSOP. Both are set.
// [RESOLVED] TR p.20: nothing outside X 0-155. [ROM] #6,8EB5 accepts X 0-239, Y 0-31: X 156-239
// is written to LCD RAM that is not visible, DOTREAD reads it back.
void DOTSET(SHORT16 x, SHORT16 y, UCHAR aOp);

// TRUE = dot on. FALSE = off or out of range.
BOOL DOTREAD(SHORT16 x, SHORT16 y);

// Line or filled box from (fromX,fromY) to (toX,toY). The pattern rotates along the line.
void LINE(SHORT16  fromX,
          SHORT16  fromY,
          SHORT16  toX,
          SHORT16  toY,
          USHORT16 pattern,
          UCHAR    dotsop);
void BOX(SHORT16  fromX,
         SHORT16  fromY,
         SHORT16  toX,
         SHORT16  toY,
         USHORT16 pattern,
         UCHAR    dotsop);

// Graphics cursor.
void GCRSRSET(SHORT16 x, SHORT16 y);
void GCRSRPOS(SHORT16 *aX, SHORT16 *aY);

// Prints c at the graphics cursor, which moves on by 6.
void PRTGCHR(CHAR c, UCHAR aOp);

// Prints aString up to the end code aEnd. Result: last + 1, the address of the end code.
const BYTE *PRTGSTR(UCHAR aEnd, const BYTE *aString, UCHAR aOp);

// [SH] Prints aString up to &00.
void PRTGSTR0(const BYTE *aString);

// Prints 1x8 dots at the graphics cursor, which moves on by 1.
void PRTGPTN(UCHAR aDots, UCHAR aOp);

// Reads 1x8 dots at the graphics cursor, downward. Dots off screen are 0.
UCHAR GPTNREAD(void);

#endif
