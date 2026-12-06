/*-------------------------------------------------------------------------
;  util layer: memory configuration: banks, slots, vertical banks of a module in S2
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"


#ifdef L_sdkSelectBank
USHORT8 sdkSelectBank(USHORT8 aPage, USHORT8 aBank) {
    USHORT8 oldBank = BANKREAD(aPage);

    BANKSET(aPage, aBank);
    return oldBank;
}
#endif


#ifdef L_sdkIsWritableRAM
BOOL sdkIsWritableRAM(USHORT8 aSlot) {
    UCHAR memType = MEMORYCHK(SLOT_BANK_FIRST(aSlot), PAGE2_ADDR_HIGH);

    if (memType == MEM_NONE || (memType & MEM_IS_ROM)) {
        return FALSE;
    }
    return !WPCHK(aSlot);
}
#endif


#ifdef L_sdkIsSlotInS0
BOOL sdkIsSlotInS0(USHORT8 aSlot) {
    USHORT8 bank;

    // 0 is unused, ADTBL+0 holds the slot of TITLE
    bank = PEEK8(S0MTB);
    if (bank == 0) {
        return FALSE;
    }
    for (; bank <= S0_BANK_LAST; bank++) {
        if ((PEEK8(ADTBL + bank) & ADTBL_SLOT) == aSlot) {
            return TRUE;
        }
    }
    return FALSE;
}
#endif


#ifdef L_sdkReadSlotRAMKB
USHORT16 sdkReadSlotRAMKB(USHORT8 aSlot) {
    // F055, F05B count 2 KB units
    return 2 * (USHORT16)PEEK8(aSlot == 1 ? S1RAMSIZ : S2RAMSIZ);
}
#endif


#ifdef L_sdkDetectVBanks
// Probes the first byte of each vBank. Above its capacity a module mirrors lower vBanks, so
// writing and reading back still works there. The end shows up as a change in vBank 0
// instead: a module only cuts upper address bits, so the first mirror always hits vBank 0.
// For n = 1 to 31: save old from vBank n, write ~old. If the read back is not ~old, the
// capacity is n. If vBank 0 no longer holds ref, vBank n is a mirror and the capacity is n.
// ~old always changes the cell. In a mirror old equals ref, so ~old always changes vBank 0.
// Without a mirror vBank 0 stays unchanged, even if ~old happens to equal ref.
static USHORT8 probeVBanks(void) {
    volatile BYTE *cell = (volatile BYTE *)S2_ADDR;
    BYTE    ref, old, inverted;
    USHORT8 vBank;

    PORT_VBANKSW = 0;
    ref = *cell;

    for (vBank = 1; vBank < VBANKS_MAX; vBank++) {
        PORT_VBANKSW = vBank;
        old = *cell;
        inverted = (BYTE)~old;
        *cell = inverted;
        if (*cell != inverted) {
            *cell = old;
            return vBank;
        }

        PORT_VBANKSW = 0;
        if (*cell != ref) {
            *cell = old;
            return vBank;
        }

        PORT_VBANKSW = vBank;
        *cell = old;
    }
    return VBANKS_MAX;
}


// Interrupts off and S2 in page 2 during the probe. __critical keeps the interrupt state of the caller.
USHORT8 sdkDetectVBanks(void) {
    USHORT8 page2Bank;
    USHORT8 vBanks;

    __critical {
        page2Bank = sdkSelectBank(S2_PAGE, S2_BANK_FIRST);
        vBanks = probeVBanks();
        PORT_VBANKSW = 0;
        BANKSET(S2_PAGE, page2Bank);
    }
    return vBanks;
}
#endif
