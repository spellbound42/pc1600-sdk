/*-------------------------------------------------------------------------
;  SDK test suite: stub of util/memory
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

void call_sdkIsWritableRAM(void)   { RET_BYTE(sdkIsWritableRAM(ARG_BYTE(0))); }
void call_sdkIsSlotInS0(void)      { RET_BYTE(sdkIsSlotInS0(ARG_BYTE(0))); }
void call_sdkReadSlotRAMKB(void)   { RET_WORD(sdkReadSlotRAMKB(ARG_BYTE(0))); }

// ret[0] = result, ret[1] = BANKREAD afterwards. The old bank is restored.
void call_sdkSelectBank(void) {
    USHORT8 page = ARG_BYTE(0);
    USHORT8 old = sdkSelectBank(page, ARG_BYTE(1));

    cb.ret[0] = old;
    cb.ret[1] = BANKREAD(page);
    BANKSET(page, old);
}

// 1 = interrupts enabled (IFF2 by LD A,I)
static UCHAR interruptsOn(void) __naked {
    __asm
        ld      a,i
        ld      a,#0
        ret     po
        inc     a
        ret
    __endasm;
}

// args[0] = bank of page 2 during the call, 0 = as it is. The bank of BASIC is restored after.
// args[1] = 1: interrupts off during the call, on again after.
// ret[0] = result, ret[1] = BANKREAD(2) afterwards, ret[2] = interruptsOn afterwards
void call_sdkDetectVBanks(void) {
    USHORT8 basic = BANKREAD(S2_PAGE);

    if (ARG_BYTE(0)) {
        BANKSET(S2_PAGE, ARG_BYTE(0));
    }
    if (ARG_BYTE(1)) {
        DI();
    }
    cb.ret[0] = sdkDetectVBanks();
    cb.ret[1] = BANKREAD(S2_PAGE);
    cb.ret[2] = interruptsOn();
    EI();
    BANKSET(S2_PAGE, basic);
}

void main(void) {
    agentRun();
}
