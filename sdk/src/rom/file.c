/*-------------------------------------------------------------------------
;  ROM layer: file
;  (c) spellbound
;
;  FILE &01DE destroys all registers, IY included. DE = FCB, C = IOCS number,
;  A = 0. Result in A.
--------------------------------------------------------------------------*/

#include "PC1600.h"

// Internal objects, shared by the wrappers of this module (README "Link granularity").
void pc1600_fileCall(void);


#ifdef L_pc1600_fileCall
// Common tail: FCB in HL, IOCS number in C.
void pc1600_fileCall(void) __naked {
    __asm
    ex      de,hl
    xor     a,a
    push    ix
    call    ROM_FILE
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_OPEN_FILE
UCHAR OPEN_FILE(BYTE *aFCB) __naked {
    aFCB;
    __asm
    ld      c,#0x0F
    jp      _pc1600_fileCall
    __endasm;
}
#endif


#ifdef L_CLOSE_FILE
UCHAR CLOSE_FILE(BYTE *aFCB) __naked {
    aFCB;
    __asm
    ld      c,#0x10
    jp      _pc1600_fileCall
    __endasm;
}
#endif


#ifdef L_SEARCH_FIRST
UCHAR SEARCH_FIRST(BYTE *aFCB) __naked {
    aFCB;
    __asm
    ld      c,#0x11
    jp      _pc1600_fileCall
    __endasm;
}
#endif


#ifdef L_SEARCH_NEXT
UCHAR SEARCH_NEXT(BYTE *aFCB) __naked {
    aFCB;
    __asm
    ld      c,#0x12
    jp      _pc1600_fileCall
    __endasm;
}
#endif


#ifdef L_DELETE_FILE
UCHAR DELETE_FILE(BYTE *aFCB) __naked {
    aFCB;
    __asm
    ld      c,#0x13
    jp      _pc1600_fileCall
    __endasm;
}
#endif


#ifdef L_SEQUENTIAL_RD
UCHAR SEQUENTIAL_RD(BYTE *aFCB) __naked {
    aFCB;
    __asm
    ld      c,#0x14
    jp      _pc1600_fileCall
    __endasm;
}
#endif


#ifdef L_SEQUENTIAL_WR
UCHAR SEQUENTIAL_WR(BYTE *aFCB) __naked {
    aFCB;
    __asm
    ld      c,#0x15
    jp      _pc1600_fileCall
    __endasm;
}
#endif


#ifdef L_CREATE_FILE
UCHAR CREATE_FILE(BYTE *aFCB) __naked {
    aFCB;
    __asm
    ld      c,#0x16
    jp      _pc1600_fileCall
    __endasm;
}
#endif


#ifdef L_RENAME_FILE
UCHAR RENAME_FILE(BYTE *aFCB) __naked {
    aFCB;
    __asm
    ld      c,#0x17
    jp      _pc1600_fileCall
    __endasm;
}
#endif


#ifdef L_SET_DMA
UCHAR SET_DMA(void *aAddr) __naked {
    aAddr;
    __asm
    ld      c,#0x1A
    jp      _pc1600_fileCall
    __endasm;
}
#endif


#ifdef L_GET_ALLOC
// Result registers: E = sectors per cluster, BC = sector size, HL = free clusters.
UCHAR GET_ALLOC(BYTE *aFCB, FileAlloc *aAlloc) __naked {
    aFCB, aAlloc;
    __asm
    push    de                  ; aAlloc
    ld      c,#0x1B
    call    _pc1600_fileCall
    ex      (sp),hl             ; HL = aAlloc, free clusters on the stack
    ld      (hl),e
    inc     hl
    ld      (hl),c
    inc     hl
    ld      (hl),b
    inc     hl
    pop     de
    ld      (hl),e
    inc     hl
    ld      (hl),d
    ret
    __endasm;
}
#endif


#ifdef L_SET_ATTRB
UCHAR SET_ATTRB(BYTE *aFCB) __naked {
    aFCB;
    __asm
    ld      c,#0x1E
    jp      _pc1600_fileCall
    __endasm;
}
#endif


#ifdef L_GET_LENGTH
// Result registers: DE = high word, HL = low word.
UCHAR GET_LENGTH(BYTE *aFCB, ULONG32 *aLength) __naked {
    aFCB, aLength;
    __asm
    push    de                  ; aLength
    ld      c,#0x23
    call    _pc1600_fileCall
    ex      (sp),hl             ; HL = aLength, low word on the stack
    pop     bc
    ld      (hl),c
    inc     hl
    ld      (hl),b
    inc     hl
    ld      (hl),e
    inc     hl
    ld      (hl),d
    ret
    __endasm;
}
#endif
