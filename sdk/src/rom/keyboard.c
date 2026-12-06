/*-------------------------------------------------------------------------
;  ROM layer: keyboard
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"


#ifdef L_KEYGET
UCHAR KEYGET(void) __naked {
    __asm
    push    ix
    call    ROM_KEYGET
    pop     ix
    ret     NC
    ld      a,#KEY_NONE
    ret
    __endasm;
}
#endif


#ifdef L_KEYGETR
UCHAR KEYGETR(void) __naked {
    __asm
    push    ix
    call    ROM_KEYGETR
    pop     ix
    ret     NC
    ld      a,#KEY_NONE
    ret
    __endasm;
}
#endif


#ifdef L_KEYGETND
UCHAR KEYGETND(void) __naked {
    __asm
    push    ix
    call    ROM_KEYGETND
    pop     ix
    ret     NC
    ld      a,#KEY_NONE
    ret
    __endasm;
}
#endif


#ifdef L_KEYDIRECT
UCHAR KEYDIRECT(void) __naked {
    __asm
    push    ix
    call    ROM_KEYDIRECT
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_KBUFSET
void KBUFSET(UCHAR aCount, const BYTE *aData) __naked {
    aCount, aData;
    __asm
    push    ix
    call    ROM_KBUFSET
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_BREAKCHK
BOOL BREAKCHK(void) __naked {
    __asm
    push    ix
    call    ROM_BREAKCHK
    pop     ix
    ld      a,#FALSE
    ret     NC
    ld      a,#TRUE
    ret
    __endasm;
}
#endif


#ifdef L_BREAKRESET
void BREAKRESET(void) __naked {
    __asm
    push    ix
    call    ROM_BREAKRESET
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_CURUDCHK
// CF = 1: cursor key, A b7/b6.
UCHAR CURUDCHK(void) __naked {
    __asm
    push    ix
    call    ROM_CURUDCHK
    pop     ix
    ret     C
    xor     a,a
    ret
    __endasm;
}
#endif


#ifdef L_KEYSTRB
UCHAR KEYSTRB(UCHAR aStrobe) __naked {
    aStrobe;
    __asm
    push    ix
    call    ROM_KEYSTRB
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_KEYAUX
BOOL KEYAUX(UCHAR aSource) __naked {
    aSource;
    __asm
    push    ix
    call    ROM_KEYAUX
    pop     ix
    sbc     a,a                 ; CF to &FF or &00
    inc     a                   ; &00 parameter error, &01 success
    ret
    __endasm;
}
#endif


#ifdef L_KEYSTATSET
void KEYSTATSET(UCHAR aStat) __naked {
    aStat;
    __asm
    push    ix
    call    ROM_KEYSTATSET
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_KEYSTATREAD
UCHAR KEYSTATREAD(void) __naked {
    __asm
    push    ix
    call    ROM_KEYSTATREAD
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_OFFCHK
BOOL OFFCHK(void) __naked {
    __asm
    push    ix
    call    ROM_OFFCHK
    pop     ix
    sbc     a,a                 ; CF to &FF or &00
    and     a,#TRUE
    ret
    __endasm;
}
#endif


#ifdef L_KEYNORM
void KEYNORM(void) __naked {
    __asm
    push    ix
    call    ROM_KEYNORM
    pop     ix
    ret
    __endasm;
}
#endif
