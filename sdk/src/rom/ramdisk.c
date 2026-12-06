/*-------------------------------------------------------------------------
;  ROM layer: RAM disk
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"


#ifdef L_WPCHK
BOOL WPCHK(USHORT8 aSlot) __naked {
    aSlot;
    __asm
    push    ix
    call    ROM_WPCHK
    pop     ix
    ld      a,#FALSE
    ret     C
    ld      a,b
    rlca                        ; b7 of B to b0
    and     a,#TRUE
    ret
    __endasm;
}
#endif


#ifdef L_SET_ID
// FILE needs DE one byte before a device name S1 or S2. The name only routes the
// call to the RAM disk, the slot comes from A [ROM], so S2 serves both slots.
// FILE destroys IY and sets &FC16.
void SET_ID(USHORT8 aSlot, const BYTE *aID) __naked {
    aSlot, aID;
    __asm
    ex      de,hl
    ld      de,#ramdiskDevice
    ld      c,#0x88
    push    ix
    call    ROM_FILE
    pop     ix
    ret
ramdiskDevice:
    .db     0x00, 0x53, 0x32, 0x00, 0x00    ; 0, "S2", padded with 0
    __endasm;
}
#endif


#ifdef L_INITMDSK
// A = slot, C = pages kept for user RAM. CF = 1: error.
BOOL INITMDSK(UCHAR aSlot, UCHAR aUserPages) __naked {
    aSlot, aUserPages;
    __asm
    ld      c,l
    push    ix
    call    ROM_INITMDSK
    pop     ix
    sbc     a,a                 ; CF to &FF or &00
    inc     a                   ; &00 error, &01 success
    ret
    __endasm;
}
#endif
