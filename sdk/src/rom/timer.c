/*-------------------------------------------------------------------------
;  ROM layer: timer
;  (c) spellbound
;
;  TIMER &01D5: IOCS number in C. Affects AF, the clock and timer routines
;  also HL and BC (TR 3.9 p.105).
--------------------------------------------------------------------------*/

#include "PC1600.h"

// Internal objects, shared by the wrappers of this module (README "Link granularity").
void pc1600_timerCall(void);


#ifdef L_pc1600_timerCall
// Common tail: IOCS number in C, other registers as the routine needs them.
void pc1600_timerCall(void) __naked {
    __asm
    push    ix
    call    ROM_TIMER
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_SINIT
void SINIT(UCHAR aState) __naked {
    aState;
    __asm
    ld      c,#0x00
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SBEEP
void SBEEP(void) __naked {
    __asm
    ld      c,#0x01
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SWRT
void SWRT(BYTE *aData) __naked {
    aData;
    __asm
    ld      c,#0x02
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SRRT
void SRRT(BYTE *aData) __naked {
    aData;
    __asm
    ld      c,#0x03
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SWWT
void SWWT(const BYTE *aData) __naked {
    aData;
    __asm
    ld      c,#0x04
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SRWT
void SRWT(BYTE *aData) __naked {
    aData;
    __asm
    ld      c,#0x05
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SWA1T
void SWA1T(const BYTE *aData) __naked {
    aData;
    __asm
    ld      c,#0x06
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SRA1T
void SRA1T(BYTE *aData) __naked {
    aData;
    __asm
    ld      c,#0x07
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SWA2T
void SWA2T(const BYTE *aData) __naked {
    aData;
    __asm
    ld      c,#0x08
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SRA2T
void SRA2T(BYTE *aData) __naked {
    aData;
    __asm
    ld      c,#0x09
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SWPASS
void SWPASS(const BYTE *aPassword) __naked {
    aPassword;
    __asm
    ex      de,hl
    ld      c,#0x0A
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SPASSCHK
BOOL SPASSCHK(const BYTE *aPassword) __naked {
    aPassword;
    __asm
    ex      de,hl
    ld      c,#0x0B
    call    _pc1600_timerCall
    ld      a,#FALSE
    ret     C
    ld      a,#TRUE
    ret
    __endasm;
}
#endif


#ifdef L_SWMSK
void SWMSK(UCHAR aMask) __naked {
    aMask;
    __asm
    ld      c,#0x10
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SRMSK
UCHAR SRMSK(void) __naked {
    __asm
    ld      c,#0x11
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SRIRQ
UCHAR SRIRQ(void) __naked {
    __asm
    ld      c,#0x12
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SRINP
UCHAR SRINP(void) __naked {
    __asm
    ld      c,#0x13
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SWPON
void SWPON(UCHAR aConditions) __naked {
    aConditions;
    __asm
    ld      c,#0x14
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SRRST
UCHAR SRRST(void) __naked {
    __asm
    ld      c,#0x15
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SKEYCHK
BOOL SKEYCHK(void) __naked {
    __asm
    ld      c,#0x16
    call    _pc1600_timerCall
    ld      a,#FALSE
    ret     C
    ld      a,#TRUE
    ret
    __endasm;
}
#endif


#ifdef L_SKEYGET
UCHAR SKEYGET(void) __naked {
    __asm
    ld      c,#0x17
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SRA0
UCHAR SRA0(void) __naked {
    __asm
    ld      c,#0x18
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SRA1
UCHAR SRA1(void) __naked {
    __asm
    ld      c,#0x19
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SRA2
UCHAR SRA2(void) __naked {
    __asm
    ld      c,#0x1A
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SRPON
UCHAR SRPON(void) __naked {
    __asm
    ld      c,#0x21
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SWAB
void SWAB(UCHAR aAlarms) __naked {
    aAlarms;
    __asm
    ld      c,#0x22
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SRAB
UCHAR SRAB(void) __naked {
    __asm
    ld      c,#0x23
    jp      _pc1600_timerCall
    __endasm;
}
#endif


#ifdef L_SWA1A
// H = upper, L = lower.
void SWA1A(UCHAR aUpper, UCHAR aLower) __naked {
    aUpper, aLower;
    __asm
    ld      h,a
    ld      c,#0x24
    jp      _pc1600_timerCall
    __endasm;
}
#endif
