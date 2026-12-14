/*-------------------------------------------------------------------------
;  util layer: tick counter on the 1/64 s timer
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"

#define BANK_0      (0x00 | USRINT_ACTIVE)  // the handler lies in page 3 of the program

// Shared by sdkStartTicks and sdkStopTicks, in the object of sdkTicks
void pc1600_tick(void);
extern UCHAR    pc1600_tickOldMask;
extern UCHAR    pc1600_tickOldBank;
extern USHORT16 pc1600_tickOldAddr;


#ifdef L_sdkTicks
volatile UCHAR  sdkTicks;
UCHAR           pc1600_tickOldMask;
UCHAR           pc1600_tickOldBank;
USHORT16        pc1600_tickOldAddr;

// Called by the ROM in the interrupt, returns with RET. Changes A and F only.
// Assembler: __naked, no frame and no register saves in the interrupt.
void pc1600_tick(void) __naked {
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
    pc1600_tickOldMask = PEEK8(USRINT2_MASK);
    pc1600_tickOldBank = PEEK8(USRINT2_BANK);
    pc1600_tickOldAddr = PEEK16(USRINT2_ADDR);
    __critical {
        POKE8(USRINT2_BANK, BANK_0);
        POKE16(USRINT2_ADDR, (USHORT16)pc1600_tick);
        POKE8(USRINT2_MASK, pc1600_tickOldMask | USRINT2_ON);
    }
}
#endif


#ifdef L_sdkStopTicks
void sdkStopTicks(void) {
    __critical {
        POKE8(USRINT2_MASK, pc1600_tickOldMask);
        POKE8(USRINT2_BANK, pc1600_tickOldBank);
        POKE16(USRINT2_ADDR, pc1600_tickOldAddr);
    }
}
#endif
