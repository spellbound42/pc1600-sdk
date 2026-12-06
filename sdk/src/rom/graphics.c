/*-------------------------------------------------------------------------
;  ROM layer: graphics
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"


#ifdef L_DOTSET
// X1POS, Y1POS, DOTSOP. The operation also goes to A, see the header.
void DOTSET(SHORT16 x, SHORT16 y, UCHAR aOp) {
    *(SHORT16 *)X1POS = x;
    *(SHORT16 *)Y1POS = y;
    *(UCHAR *)DOTSOP  = aOp;
    __asm
    push    ix
    ld      a,(#DOTSOP)
    call    ROM_DOTSET
    pop     ix
    __endasm;
}
#endif


#ifdef L_DOTREAD
// X1POS, Y1POS. Result A = &01 on, &00 off.
BOOL DOTREAD(SHORT16 x, SHORT16 y) __naked {
    x, y;
    __asm
    ld      (#X1POS),hl
    ld      (#Y1POS),de
    push    ix
    call    ROM_DOTREAD
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_LINE
void LINE(SHORT16  fromX,
          SHORT16  fromY,
          SHORT16  toX,
          SHORT16  toY,
          USHORT16 pattern,
          UCHAR    dotsop) {
    *(SHORT16 *)X1POS   = fromX;
    *(SHORT16 *)Y1POS   = fromY;
    *(SHORT16 *)X2POS   = toX;
    *(SHORT16 *)Y2POS   = toY;
    *(USHORT16 *)LINPTN = pattern;
    *(UCHAR *)DOTSOP    = dotsop;
    __asm
    push    ix
    call    ROM_LINE
    pop     ix
    __endasm;
}
#endif


#ifdef L_BOX
void BOX(SHORT16  fromX,
         SHORT16  fromY,
         SHORT16  toX,
         SHORT16  toY,
         USHORT16 pattern,
         UCHAR    dotsop) {
    *(SHORT16 *)X1POS   = fromX;
    *(SHORT16 *)Y1POS   = fromY;
    *(SHORT16 *)X2POS   = toX;
    *(SHORT16 *)Y2POS   = toY;
    *(USHORT16 *)LINPTN = pattern;
    *(UCHAR *)DOTSOP    = dotsop;
    __asm
    push    ix
    call    ROM_BOX
    pop     ix
    __endasm;
}
#endif


#ifdef L_GCRSRSET
// DE = X, BC = Y.
void GCRSRSET(SHORT16 x, SHORT16 y) __naked {
    x, y;
    __asm
    ld      b,d
    ld      c,e
    ex      de,hl
    push    ix
    call    ROM_GCRSRSET
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_GCRSRPOS
// Result DE = X, BC = Y.
void GCRSRPOS(SHORT16 *aX, SHORT16 *aY) __naked {
    aX, aY;
    __asm
    push    hl                  ; aX
    push    de                  ; aY
    push    ix
    call    ROM_GCRSRPOS
    pop     ix
    pop     hl
    ld      (hl),c
    inc     hl
    ld      (hl),b
    pop     hl
    ld      (hl),e
    inc     hl
    ld      (hl),d
    ret
    __endasm;
}
#endif


#ifdef L_PRTGCHR
// A = character, DOTSOP.
void PRTGCHR(CHAR c, UCHAR aOp) __naked {
    c, aOp;
    __asm
    ld      b,a
    ld      a,l
    ld      (#DOTSOP),a
    ld      a,b
    push    ix
    call    ROM_PRTGCHR
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_PRTGSTR
// A = end code, DE = string, DOTSOP. Result DE = last + 1.
// Three parameters, so PRTGSTR runs on statics.
static UCHAR        pgEnd;
static const BYTE  *pgString;
const BYTE *PRTGSTR(UCHAR aEnd, const BYTE *aString, UCHAR aOp) {
    *(UCHAR *)DOTSOP = aOp;
    pgEnd    = aEnd;
    pgString = aString;
    __asm
    push    ix
    ld      de,(#_pgString)
    ld      a,(#_pgEnd)
    call    ROM_PRTGSTR
    pop     ix
    ld      (#_pgString),de
    __endasm;
    return pgString;
}
#endif


#ifdef L_PRTGSTR0
// DE = string.
void PRTGSTR0(const BYTE *aString) __naked {
    aString;
    __asm
    ex      de,hl
    push    ix
    call    ROM_PRTGSTR0
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_PRTGPTN
// A = dots, DOTSOP.
void PRTGPTN(UCHAR aDots, UCHAR aOp) __naked {
    aDots, aOp;
    __asm
    ld      b,a
    ld      a,l
    ld      (#DOTSOP),a
    ld      a,b
    push    ix
    call    ROM_PRTGPTN
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_GPTNREAD
UCHAR GPTNREAD(void) __naked {
    __asm
    push    ix
    call    ROM_GPTNREAD
    pop     ix
    ret
    __endasm;
}
#endif
