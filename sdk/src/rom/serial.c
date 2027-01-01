/*-------------------------------------------------------------------------
;  ROM layer: serial
;  (c) spellbound
;
;  COM &01D8: IOCS number in C, channel in D where needed. Affects AF, AF'
;  and the registers named per routine (TR 3.6.3 p.67).
--------------------------------------------------------------------------*/

#include "PC1600.h"

// Internal objects, shared by the wrappers of this module (README "Link granularity").
void _sdkComCall(void);
void _sdkComEnable(void);
extern UCHAR _sdkComChannel, _sdkComSignals, _sdkComTimeout, _sdkComFunc;


#ifdef L__sdkComCall
// Common tail: IOCS number in C, other registers as the routine needs them.
void _sdkComCall(void) __naked {
    __asm
    push    ix
    call    ROM_COM
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_CRESET
void CRESET(UCHAR aState) __naked {
    aState;
    __asm
    ld      c,#0x00
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CWCOM
// HL = parameters, D = channel.
void CWCOM(UCHAR aChannel, const BYTE *aParams) __naked {
    aChannel, aParams;
    __asm
    ex      de,hl
    ld      d,a
    ld      c,#0x01
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CRCOM
// D = channel. Result DE = address of the parameters.
const BYTE *CRCOM(UCHAR aChannel) __naked {
    aChannel;
    __asm
    ld      d,a
    ld      c,#0x02
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CSNDA
UCHAR CSNDA(UCHAR aData) __naked {
    aData;
    __asm
    ld      c,#0x03
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CRCVA
UCHAR CRCVA(UCHAR *aData) __naked {
    aData;
    __asm
    push    hl
    ld      c,#0x04
    call    __sdkComCall
    pop     hl
    ld      (hl),a
    ld      a,#CRCV_ERROR
    ret     C
    ld      a,#CRCV_OK
    ret
    __endasm;
}
#endif


#ifdef L_CRCVERR
UCHAR CRCVERR(void) __naked {
    __asm
    ld      c,#0x05
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CWIDTH
// D = channel.
void CWIDTH(UCHAR aChannel, UCHAR aWidth) __naked {
    aChannel, aWidth;
    __asm
    ld      d,a
    ld      a,l
    ld      c,#0x06
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CRCV1
// CF = 1 error first, then ZF = 1 no data.
UCHAR CRCV1(UCHAR *aData) __naked {
    aData;
    __asm
    push    hl
    ld      c,#0x07
    call    __sdkComCall
    pop     hl
    ld      (hl),a
    ld      a,#CRCV_ERROR
    ret     C
    ld      a,#CRCV_NODATA
    ret     Z
    ld      a,#CRCV_OK
    ret
    __endasm;
}
#endif


#ifdef L_CNUMRCV
USHORT16 CNUMRCV(void) __naked {
    __asm
    ld      c,#0x09
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CNUMFRE
USHORT16 CNUMFRE(void) __naked {
    __asm
    ld      c,#0x0A
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CSETEOL
// D = channel.
void CSETEOL(UCHAR aChannel, UCHAR aEOL) __naked {
    aChannel, aEOL;
    __asm
    ld      d,a
    ld      a,l
    ld      c,#0x0B
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CZONE
// D = channel.
void CZONE(UCHAR aChannel, UCHAR aZone) __naked {
    aChannel, aZone;
    __asm
    ld      d,a
    ld      a,l
    ld      c,#0x0C
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CSNDEOL
UCHAR CSNDEOL(void) __naked {
    __asm
    ld      c,#0x0D
    call    __sdkComCall
    ret     C
    xor     a,a
    ret
    __endasm;
}
#endif


#ifdef L_CSETHS
void CSETHS(void) __naked {
    __asm
    ld      c,#0x0E
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CRESHS
void CRESHS(void) __naked {
    __asm
    ld      c,#0x0F
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CWOUTS
// D = channel, E = signals.
void CWOUTS(UCHAR aChannel, UCHAR aSignals) __naked {
    aChannel, aSignals;
    __asm
    ld      d,a
    ld      e,l
    ld      c,#0x10
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CRCTRL
// D = channel.
UCHAR CRCTRL(UCHAR aChannel) __naked {
    aChannel;
    __asm
    ld      d,a
    ld      c,#0x11
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CWDEV
void CWDEV(UCHAR aDevice) __naked {
    aDevice;
    __asm
    ld      c,#0x12
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CRDEV
UCHAR CRDEV(void) __naked {
    __asm
    ld      c,#0x13
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L__sdkComEnable
// D = channel, E = signals, B = timeout. Three parameters, so CESND and CERCV run on
// these variables.
UCHAR _sdkComChannel, _sdkComSignals, _sdkComTimeout, _sdkComFunc;
void _sdkComEnable(void) {
    __asm
    push    ix
    ld      a,(#__sdkComChannel)
    ld      d,a
    ld      a,(#__sdkComSignals)
    ld      e,a
    ld      a,(#__sdkComTimeout)
    ld      b,a
    ld      a,(#__sdkComFunc)
    ld      c,a
    call    ROM_COM
    pop     ix
    __endasm;
}
#endif


#ifdef L_CESND
void CESND(UCHAR aChannel, UCHAR aSignals, UCHAR aTimeout) {
    _sdkComChannel = aChannel;
    _sdkComSignals = aSignals;
    _sdkComTimeout = aTimeout;
    _sdkComFunc    = 0x14;
    _sdkComEnable();
}
#endif


#ifdef L_CERCV
void CERCV(UCHAR aChannel, UCHAR aSignals, UCHAR aTimeout) {
    _sdkComChannel = aChannel;
    _sdkComSignals = aSignals;
    _sdkComTimeout = aTimeout;
    _sdkComFunc    = 0x15;
    _sdkComEnable();
}
#endif


#ifdef L_CSBRK
// B = count. Result A = &00 ok, &01 BREAK key.
BOOL CSBRK(UCHAR aCount) __naked {
    aCount;
    __asm
    ld      b,a
    ld      c,#0x16
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CSRCVB
// HL = size.
UCHAR CSRCVB(USHORT16 aSize) __naked {
    aSize;
    __asm
    ld      c,#0x17
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CCLRSB
void CCLRSB(void) __naked {
    __asm
    ld      c,#0x1B
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CCLRRB
void CCLRRB(void) __naked {
    __asm
    ld      c,#0x1C
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CREOL
UCHAR CREOL(void) __naked {
    __asm
    ld      c,#0x1D
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CRZONE
UCHAR CRZONE(void) __naked {
    __asm
    ld      c,#0x1E
    jp      __sdkComCall
    __endasm;
}
#endif


#ifdef L_CRWIDTH
UCHAR CRWIDTH(void) __naked {
    __asm
    ld      c,#0x1F
    jp      __sdkComCall
    __endasm;
}
#endif
