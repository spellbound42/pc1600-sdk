/*-------------------------------------------------------------------------
;  SDK test suite: stub of rom/graphics
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

#define S16(o)  ((SHORT16)ARG_WORD(o))
#define IN      ((const BYTE *)BUF)

void call_CLS(void)      { CLS(); }
void call_PRTANK(void)   { CRSRSET(0, 0); RET_BYTE(PRTANK(ARG_BYTE(0))); }
void call_DOTSET(void)   { DOTSET(S16(0), S16(2), ARG_BYTE(4)); }
void call_DOTREAD(void)  { RET_BYTE(DOTREAD(S16(0), S16(2))); }
void call_LINE(void)     { LINE(S16(0), S16(2), S16(4), S16(6), ARG_WORD(8), ARG_BYTE(10)); }
void call_BOX(void)      { BOX(S16(0), S16(2), S16(4), S16(6), ARG_WORD(8), ARG_BYTE(10)); }
void call_GCRSRSET(void) { GCRSRSET(S16(0), S16(2)); }
void call_PRTGCHR(void)  { PRTGCHR(ARG_BYTE(0), ARG_BYTE(1)); }
void call_PRTGSTR(void)  { RET_PTR(PRTGSTR(ARG_BYTE(0), IN, ARG_BYTE(1))); }
void call_PRTGSTR0(void) { PRTGSTR0(IN); }
void call_PRTGPTN(void)  { PRTGPTN(ARG_BYTE(0), ARG_BYTE(1)); }
void call_GPTNREAD(void) { RET_BYTE(GPTNREAD()); }

// ret[0..1] = X, ret[2..3] = Y.
void call_GCRSRPOS(void) {
    SHORT16 x, y;
    GCRSRPOS(&x, &y);
    *(SHORT16 *)&cb.ret[0] = x;
    *(SHORT16 *)&cb.ret[2] = y;
}

// [CONFLICT] of DOTSET: DOTSOP = args[4], A = args[5], the ROM called directly.
static UCHAR rawA;
void call_DOTSET_RAW(void) {
    *(SHORT16 *)X1POS = S16(0);
    *(SHORT16 *)Y1POS = S16(2);
    *(UCHAR *)DOTSOP  = ARG_BYTE(4);
    rawA = ARG_BYTE(5);
    __asm
    push    ix
    ld      a,(#_rawA)
    call    ROM_DOTSET
    pop     ix
    __endasm;
}

void main(void) {
    agentRun();
}
