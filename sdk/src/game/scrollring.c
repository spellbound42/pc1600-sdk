/*-------------------------------------------------------------------------
;  game layer: scroll rings, a background that scrolls sideways
;  (c) spellbound
--------------------------------------------------------------------------*/

#include <string.h>
#include "PC1600.h"

// of game/sprite: cuts a strip off at the edges of the screen, returns the visible columns
extern USHORT8 _sdkSpriteSkip;      // columns cut off on the left
extern USHORT8 _sdkSpriteWidth;     // visible columns
USHORT8 _sdkClipSprite(BYTE *aScreen, USHORT8 aWidth, SHORT16 aX, SHORT8 aY);


#ifdef L_sdkDrawScrollRing
void sdkDrawScrollRing(BYTE *aScreen, const ScrollRing *aRing) {
    USHORT8 line;
    USHORT8 count = (USHORT8)(0 - aRing->first);        // columns up to the end of the ring. All 256
                                                        // give 0: the second copy takes the line

    for (line = aRing->line; line; line--) {
        aScreen += LCD_LINE_SIZE;
    }
    if (count > LCD_LINE_SIZE) {
        count = LCD_LINE_SIZE;
    }
    memcpy(aScreen, aRing->columns + aRing->first, count);
    if (count < LCD_LINE_SIZE) {
        memcpy(aScreen + count, aRing->columns, LCD_LINE_SIZE - count);
    }
}
#endif


#ifdef L_sdkIsSpriteHittingRing
static UCHAR  column;               // index in the ring of the first visible column
static SHORT8 down;                 // dots from the top of the ring down to the top of the strip, -7 to 7

// Assembler: the speed of the loop, a game runs it in each frame.
// The shift is a jump into a chain of 7 shifts, one chain per direction.
static BOOL hitsColumns(const BYTE *aColumn, const BYTE *aDots) __naked {
    aColumn; aDots;                             // HL, DE
    __asm
        push    ix
        push    hl
        ld      a, (_down)
        ld      c, a
        rla
        jr      c, up
        ld      hl, #compare
        ld      b, #0                           ; carry is clear
        sbc     hl, bc                          ; one ADD A,A per dot
        jr      start
    up:
        ld      hl, #shiftedUp
        ld      b, #0xFF
        add     hl, bc
        add     hl, bc                          ; one SRL A per dot, 2 bytes each
    start:
        push    hl
        pop     ix
        pop     hl                              ; HL = columns of the ring, DE = dots
        ld      a, (_column)
        ld      c, a                            ; C = index in the ring, 0 = its end is reached
        ld      a, (__sdkSpriteWidth)
        ld      b, a
    next:
        ld      a, (de)
        inc     de
        jp      (ix)
        srl     a
        srl     a
        srl     a
        srl     a
        srl     a
        srl     a
        srl     a
    shiftedUp:
        jr      compare
        add     a, a
        add     a, a
        add     a, a
        add     a, a
        add     a, a
        add     a, a
        add     a, a
    compare:
        and     a, (hl)
        jr      nz, hit
        inc     hl
        inc     c
        jr      nz, inside
        dec     h                               ; back to the begin of the ring, 256 columns
    inside:
        djnz    next
        pop     ix
        ret                                     ; A = 0: FALSE
    hit:
        ld      a, #TRUE
        pop     ix
        ret
    __endasm;
}


BOOL sdkIsSpriteHittingRing(const ScrollRing *aRing, const BYTE *aDots, USHORT8 aWidth, SHORT16 aX, SHORT8 aY) {
    down = aY - (aRing->line << 3);
    if (down <= -8 || down >= 8) {
        return FALSE;
    }
    if (!_sdkClipSprite((BYTE *)0, aWidth, aX, aY)) {   // the place in the screen is not used
        return FALSE;
    }
    column = aRing->first + (UCHAR)aX + _sdkSpriteSkip;
    return hitsColumns(aRing->columns + column, aDots + _sdkSpriteSkip);
}
#endif
