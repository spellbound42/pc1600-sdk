/*-------------------------------------------------------------------------
;  ROM layer: bank call
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"


#ifdef L_BANKCALL
// A2 = bank, HL2 = address (A', HL').
void BANKCALL(UCHAR aBank, BankTarget aAddr) __naked {
    aBank, aAddr;
    __asm
    push    ix
    push    de
    exx
    pop     hl                  ; HL2 = address
    exx
    .db     0x08                ; EX AF,AF2, A2 = bank
    call    ROM_BANKCALL
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_BANKJUMP
// A2 = bank, HL2 = address (A', HL'). A target that returns comes back to the caller.
void BANKJUMP(UCHAR aBank, BankTarget aAddr) __naked {
    aBank, aAddr;
    __asm
    push    de
    exx
    pop     hl                  ; HL2 = address
    exx
    .db     0x08                ; EX AF,AF2, A2 = bank
    jp      ROM_BANKJUMP
    __endasm;
}
#endif


#ifdef L_JPHLA
// A = bank, HL = address. Returns through BANKJP when the target returns.
void JPHLA(UCHAR aBank, BankTarget aAddr) __naked {
    aBank, aAddr;
    __asm
    push    ix
    ex      de,hl
    call    ROM_JPHLA
    pop     ix
    ret
    __endasm;
}
#endif
