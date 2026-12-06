/*-------------------------------------------------------------------------
;  ROM layer: memory
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"


#ifdef L_BANKREAD
USHORT8 BANKREAD(USHORT8 aPage) __naked {
    aPage;
    __asm
    push    ix
    ld      b,a
    call    ROM_BANKREAD
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_BANKSET
BOOL BANKSET(USHORT8 aPage, USHORT8 aMainBank) __naked {
    aPage, aMainBank;
    __asm
    push    ix
    ld      b,a
    ld      a,l
    call    ROM_BANKSET
    pop     ix
    ld      a,#TRUE
    ret     NC
    ld      a,#FALSE
    ret
    __endasm;
}
#endif


#ifdef L_MEMORYCHK
UCHAR MEMORYCHK(USHORT8 aBank, UCHAR aAddrHigh) __naked {
    aBank, aAddrHigh;
    __asm
    push    ix
    ld      d,a
    ld      e,l
    call    ROM_MEMORYCHK
    pop     ix
    ret     NC
    ld      a,#0x00
    ret
    __endasm;
}
#endif


#ifdef L_SSLOTMP
void SSLOTMP(void) __naked {
    __asm
    push    ix
    call    ROM_SSLOTMP
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_SETPRSLOT
void SETPRSLOT(void) __naked {
    __asm
    push    ix
    call    ROM_SETPRSLOT
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_SLOT1MAP
void SLOT1MAP(UCHAR aMapping) __naked {
    aMapping;
    __asm
    push    ix
    call    ROM_SLOT1MAP
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_SLOT2MAP
void SLOT2MAP(UCHAR aMapping) __naked {
    aMapping;
    __asm
    push    ix
    call    ROM_SLOT2MAP
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_EXROMWK
// C = module, DE = size.
void EXROMWK(UCHAR aModule, USHORT16 aSize) __naked {
    aModule, aSize;
    __asm
    ld      c,a
    push    ix
    call    ROM_EXROMWK
    pop     ix
    ret
    __endasm;
}
#endif

