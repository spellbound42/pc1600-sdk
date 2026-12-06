/*-------------------------------------------------------------------------
;  ROM layer: beep
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"


#ifdef L_BOUT
// A = tone, BC = duration, DE = count. Three parameters, so BOUT runs on statics.
static UCHAR    beepTone;
static USHORT16 beepDuration, beepCount;
static BOOL     beepBreak;
BOOL BOUT(UCHAR aTone, USHORT16 aDuration, USHORT16 aCount) {
    beepTone     = aTone;
    beepDuration = aDuration;
    beepCount    = aCount;
    __asm
    push    ix
    ld      bc,(#_beepDuration)
    ld      de,(#_beepCount)
    ld      a,(#_beepTone)
    call    ROM_BOUT
    pop     ix
    sbc     a,a                 ; CF to &FF or &00
    and     a,#TRUE
    ld      (#_beepBreak),a
    __endasm;
    return beepBreak;
}
#endif


#ifdef L_SOUT
// A = tone, BC = duration.
BOOL SOUT(UCHAR aTone, USHORT16 aDuration) __naked {
    aTone, aDuration;
    __asm
    ld      b,d
    ld      c,e
    push    ix
    call    ROM_SOUT
    pop     ix
    ld      a,#FALSE
    ret     NC
    ld      a,#TRUE
    ret
    __endasm;
}
#endif


#ifdef L_SWAIT
// BC = time.
BOOL SWAIT(USHORT16 aTime) __naked {
    aTime;
    __asm
    ld      b,h
    ld      c,l
    push    ix
    call    ROM_SWAIT
    pop     ix
    ld      a,#FALSE
    ret     NC
    ld      a,#TRUE
    ret
    __endasm;
}
#endif


#ifdef L_BONOFF
// Parameter in b0 of MODEF, no register.
void BONOFF(BOOL aOff) {
    if (aOff) {
        POKE8(MODEF, PEEK8(MODEF) | 0x01);
    } else {
        POKE8(MODEF, PEEK8(MODEF) & ~0x01);
    }
    __asm
    push    ix
    call    ROM_BONOFF
    pop     ix
    __endasm;
}
#endif


#ifdef L_BON
void BON(void) __naked {
    __asm
    push    ix
    call    ROM_BON
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_BUZON
void BUZON(void) __naked {
    __asm
    push    ix
    call    ROM_BUZON
    pop     ix
    ret
    __endasm;
}
#endif
