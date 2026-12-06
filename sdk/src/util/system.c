/*-------------------------------------------------------------------------
;  util layer: system state
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"


#ifdef L_sdkIsDirectMode
BOOL sdkIsDirectMode(void) {
    return PEEK16(CURLINE) == 0;
}
#endif


#ifdef L_sdkReadAvailableRAM
// Assembler: the label needs it, and C with inline assembler gets a frame with IX, about 40
// instead of 18 bytes. The label pc1600_dataEnd marks the end of the data: crt0 orders the area
// _HEAP behind all data areas.
USHORT16 sdkReadAvailableRAM(BYTE **aStart) __naked {
    aStart;
    __asm
    ld      de, #_pc1600_dataEnd
    ld      (hl), e                 ; HL = aStart
    inc     hl
    ld      (hl), d
    ld      hl, (#PTRG)
    or      a, a
    sbc     hl, de                  ; PTRG - end of the data
    ex      de, hl                  ; result in DE
    ret     NC
    ld      de, #0                  ; the data reach PTRG
    ret
    .area   _HEAP
_pc1600_dataEnd::
    .area   _CODE
    __endasm;
}
#endif
