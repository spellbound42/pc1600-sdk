/*-------------------------------------------------------------------------
;  util layer: tick counter on the 1/64 s timer
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"

#define BANK_0      (0x00 | USRINT_ACTIVE)  // the internal RAM in page 3, slot 1 in page 2

// Shared by sdkStartTicks and sdkStopTicks, in the object of sdkTicks
void _sdkTick(void);
extern UCHAR    _sdkTickOldMask;
extern UCHAR    _sdkTickOldBank;
extern USHORT16 _sdkTickOldAddr;

// sdkTicks at the begin of the frame, shared by sdkStartFrame and sdkReadFrameTicks
extern UCHAR    _sdkFrameStart;


#ifdef L_sdkTicks
volatile UCHAR  sdkTicks;
UCHAR           _sdkTickOldMask;
UCHAR           _sdkTickOldBank;
USHORT16        _sdkTickOldAddr;

// Called by the ROM in the interrupt, returns with RET. Changes A and F only.
// Assembler: __naked, no frame and no register saves in the interrupt.
void _sdkTick(void) __naked {
    __asm
        ld      a, (_sdkTicks)
        inc     a
        ld      (_sdkTicks), a
        ret
    __endasm;
}
#endif


#ifdef L_sdkStartTicks
// __critical keeps the interrupt state of the caller.
void sdkStartTicks(void) {
    _sdkTickOldMask = PEEK8(USRINT2_MASK);
    _sdkTickOldBank = PEEK8(USRINT2_BANK);
    _sdkTickOldAddr = PEEK16(USRINT2_ADDR);
    __critical {
        POKE8(USRINT2_BANK, BANK_0);
        POKE16(USRINT2_ADDR, (USHORT16)_sdkTick);
        POKE8(USRINT2_MASK, _sdkTickOldMask | USRINT2_ON);
    }
}
#endif


#ifdef L_sdkStopTicks
void sdkStopTicks(void) {
    __critical {
        POKE8(USRINT2_MASK, _sdkTickOldMask);
        POKE8(USRINT2_BANK, _sdkTickOldBank);
        POKE16(USRINT2_ADDR, _sdkTickOldAddr);
    }
}
#endif


#ifdef L__sdkFrameStart
UCHAR _sdkFrameStart;
#endif


#ifdef L_sdkStartFrame
void sdkStartFrame(void) {
    _sdkFrameStart = sdkTicks;
}
#endif


#ifdef L_sdkReadFrameTicks
UCHAR sdkReadFrameTicks(void) {
    return (UCHAR)(sdkTicks - _sdkFrameStart);
}
#endif
