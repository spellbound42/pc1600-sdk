/*-------------------------------------------------------------------------
;  ROM layer: power
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"


#ifdef L_APO
void APO(void) __naked {
    __asm
    push    ix
    call    ROM_APO
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_POCLOS
void POCLOS(void) __naked {
    __asm
    push    ix
    call    ROM_POCLOS
    pop     ix
    ret
    __endasm;
}
#endif
