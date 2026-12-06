/*-------------------------------------------------------------------------
;  ROM layer: display
;  (c) spellbound
;
;  sdcccall(1): first parameter in A (8 bit) or HL (16 bit), second in L
;  (8 bit after A) or DE, all others on the stack, removed by the callee.
;  Result in A (8 bit) or DE (16 bit).
;  SDCC expects IX to survive a call, the ROM does not promise that.
;  This applies to all modules in src/rom/.
--------------------------------------------------------------------------*/

#include "PC1600.h"


// --- Text ---

#ifdef L_PRTANK
BOOL PRTANK(CHAR c) __naked {
    c;
    __asm
    push    ix
    call    ROM_PRTANK
    pop     ix
    sbc     a,a                 ; CF to &FF or &00
    and     a,#TRUE
    ret
    __endasm;
}
#endif


#ifdef L_PRTASTR
// A = end code, DE = string. Result DE = last shown + 1.
const BYTE *PRTASTR(UCHAR aEnd, const BYTE *aString) __naked {
    aEnd, aString;
    __asm
    push    ix
    call    ROM_PRTASTR
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_PRTASTR0
void PRTASTR0(const BYTE *aString) __naked {
    aString;
    __asm
    ex      de,hl
    push    ix
    call    ROM_PRTASTR0
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_PRTBSTR
void PRTBSTR(UCHAR aEnd, const BYTE *aString) __naked {
    aEnd, aString;
    __asm
    push    ix
    call    ROM_PRTBSTR
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_PRTBSTR0
void PRTBSTR0(const BYTE *aString) __naked {
    aString;
    __asm
    ex      de,hl
    push    ix
    call    ROM_PRTBSTR0
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_ERSSTR
// B = count. A = 0: D = X, E = Y. A = 1: DE = X, HL = Y. CF = 1: B = rest.
// Four parameters, so ERSSTR runs on statics.
static UCHAR    ersMode, ersCount;
static USHORT16 ersDE, ersHL;
UCHAR ERSSTR(BOOL aGraphics, UCHAR aCount, SHORT16 aX, SHORT16 aY) {
    ersMode  = aGraphics ? 1 : 0;
    ersCount = aCount;
    ersDE    = aGraphics ? (USHORT16)aX : (USHORT16)(((UCHAR)aX << 8) | (UCHAR)aY);
    ersHL    = (USHORT16)aY;
    __asm
    push    ix
    ld      a,(#_ersCount)
    ld      b,a
    ld      de,(#_ersDE)
    ld      hl,(#_ersHL)
    ld      a,(#_ersMode)
    call    ROM_ERSSTR
    pop     ix
    sbc     a,a                 ; CF to &FF or &00
    and     a,b
    ld      (#_ersCount),a
    __endasm;
    return ersCount;
}
#endif


#ifdef L_RVSCHR
// D = X, E = Y, A = count. Three parameters, so RVSCHR runs on statics.
static UCHAR rvsX, rvsY, rvsCount;
BOOL RVSCHR(UCHAR x, UCHAR y, UCHAR aCount) {
    rvsX     = x;
    rvsY     = y;
    rvsCount = aCount;
    __asm
    push    ix
    ld      a,(#_rvsX)
    ld      d,a
    ld      a,(#_rvsY)
    ld      e,a
    ld      a,(#_rvsCount)
    call    ROM_RVSCHR
    pop     ix
    sbc     a,a                 ; CF to &FF or &00
    inc     a                   ; &00 out of range, &01 success
    ld      (#_rvsCount),a
    __endasm;
    return rvsCount;
}
#endif


#ifdef L_CRSRSET
BOOL CRSRSET(UCHAR x, UCHAR y) __naked {
    x,y;
    __asm
    push    ix
    ld      d,a
    ld      e,l
    call    ROM_CRSRSET
    pop     ix
    sbc     a,a                 ; CF to &FF or &00
    inc     a                   ; &00 out of range, &01 success
    ret
    __endasm;
}
#endif


#ifdef L_CRSRPOS
USHORT16 CRSRPOS(void) __naked {
    __asm
    push    ix
    call    ROM_CRSRPOS
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_CRSRSTAT
void CRSRSTAT(UCHAR aType) __naked {
    aType;
    __asm
    push    ix
    call    ROM_CRSRSTAT
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_SETANK
void SETANK(void) __naked {
    __asm
    push    ix
    call    ROM_SETANK
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_LWIDTH
void LWIDTH(UCHAR aWidth) __naked {
    aWidth;
    __asm
    push    ix
    call    ROM_LWIDTH
    pop     ix
    ret
    __endasm;
}
#endif


// --- Screen ---

#ifdef L_CLS
void CLS(void) __naked {
    __asm
    push    ix
    call    ROM_CLS
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_BSPCTR
// A = &01 on, &00 off.
void BSPCTR(BOOL aOn) __naked {
    aOn;
    __asm
    push    ix
    call    ROM_BSPCTR
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_UPSCRL
void UPSCRL(void) __naked {
    __asm
    push    ix
    call    ROM_UPSCRL
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_DWNSCRL
void DWNSCRL(void) __naked {
    __asm
    push    ix
    call    ROM_DWNSCRL
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_INS1LN
void INS1LN(UCHAR aLine) __naked {
    aLine;
    __asm
    push    ix
    call    ROM_INS1LN
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_ERS1LN
void ERS1LN(UCHAR aLine) __naked {
    aLine;
    __asm
    push    ix
    call    ROM_ERS1LN
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_SAVELCD
// A = line, DE = address.
void SAVELCD(UCHAR aLine, BYTE *aBuffer) __naked {
    aLine, aBuffer;
    __asm
    push    ix
    call    ROM_SAVELCD
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_LOADLCD
void LOADLCD(UCHAR aLine, const BYTE *aBuffer) __naked {
    aLine, aBuffer;
    __asm
    push    ix
    call    ROM_LOADLCD
    pop     ix
    ret
    __endasm;
}
#endif


// --- Status symbols ---

#ifdef L_SMBLREAD
// B = set. Result A.
UCHAR SMBLREAD(UCHAR aSet) __naked {
    aSet;
    __asm
    ld      b,a
    push    ix
    call    ROM_SMBLREAD
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_SMBLSET
// B = set, A = bits.
void SMBLSET(UCHAR aSet, UCHAR aBits) __naked {
    aSet, aBits;
    __asm
    ld      b,a
    ld      a,l
    push    ix
    call    ROM_SMBLSET
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_STATSYMGET
UCHAR STATSYMGET(UCHAR aLine) __naked {
    aLine;
    __asm
    push    ix
    call    ROM_STATSYMGET
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_STATSYMSET
// A = line, B = bits.
void STATSYMSET(UCHAR aLine, UCHAR aBits) __naked {
    aLine, aBits;
    __asm
    ld      b,l
    push    ix
    call    ROM_STATSYMSET
    pop     ix
    ret
    __endasm;
}
#endif


// --- Character set ---

#ifdef L_CGMODE
void CGMODE(UCHAR aMode) __naked {
    aMode;
    __asm
    push    ix
    call    ROM_CGMODE
    pop     ix
    ret
    __endasm;
}
#endif


#ifdef L_CGSET80
// A = bank, DE = table. [ROM] #6,898A loses A (LD A,D / OR E tests DE = 0) and writes D OR E,
// or 0 for the normal table, to UPACGB. So the wrapper writes UPACGB itself.
#define CG_NORMAL_BANK  6       // bank of the normal table &AFE4, as CGNORM80 sets it
// Both are set before the asm block: the ROM changes DE, where SDCC may keep aTable.
static const BYTE *cgTable;
static UCHAR      cgBank;
void CGSET80(UCHAR aBank, const BYTE *aTable) {
    cgTable = aTable;
    cgBank  = aTable ? aBank : CG_NORMAL_BANK;
    __asm
    push    ix
    ld      de,(#_cgTable)
    call    ROM_CGSET80
    pop     ix
    ld      a,(#_cgBank)
    ld      (#UPACGB),a
    __endasm;
}
#endif


#ifdef L_CGNORM80
void CGNORM80(void) __naked {
    __asm
    push    ix
    call    ROM_CGNORM80
    pop     ix
    ret
    __endasm;
}
#endif
