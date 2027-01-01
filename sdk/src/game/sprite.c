/*-------------------------------------------------------------------------
;  game layer: sprites, small pictures at any position of the screen
;  (c) spellbound
;
;  A strip covers one text line of the screen, or two if aY is no multiple of 8.
;  _sdkClipSprite cuts it off at the edges and finds these lines, the loops over
;  the columns shift each byte to 16 bits: low byte = upper line, high byte = lower.
--------------------------------------------------------------------------*/

#include "PC1600.h"

#define SCREEN_HEIGHT   (LCD_LINES * 8)

// _sdkSpriteLines
#define LINE_UPPER      0x01        // the upper line is on the screen
#define LINE_LOWER      0x02        // the lower line is on the screen and gets dots


extern USHORT8 _sdkSpriteSkip;      // columns cut off on the left
extern USHORT8 _sdkSpriteWidth;     // visible columns
extern USHORT8 _sdkSpriteShift;     // dots below the top of the upper line, 0-7
extern BYTE    _sdkSpriteLines;     // LINE_
extern BYTE    *_sdkSpriteMiddle;   // half a line behind the first column in the upper line: the index
                                    // registers reach both lines from there
USHORT8 _sdkClipSprite(BYTE *aScreen, USHORT8 aWidth, SHORT16 aX, SHORT8 aY);


#ifdef L__sdkClipSprite
USHORT8 _sdkSpriteSkip;
USHORT8 _sdkSpriteWidth;
USHORT8 _sdkSpriteShift;
BYTE    _sdkSpriteLines;
BYTE    *_sdkSpriteMiddle;

// Cuts a strip off at the edges of the screen, returns the number of visible columns.
// 0: nothing to draw, the variables are not valid then.
USHORT8 _sdkClipSprite(BYTE *aScreen, USHORT8 aWidth, SHORT16 aX, SHORT8 aY) {
    static const SHORT16 middles[1 + LCD_LINES] = {     // of the upper line, from one above the screen on
        -LCD_LINE_SIZE / 2, LCD_LINE_SIZE / 2, 3 * LCD_LINE_SIZE / 2, 5 * LCD_LINE_SIZE / 2, 7 * LCD_LINE_SIZE / 2
    };
    UCHAR   row = aY + 8;                       // one comparison for both ends: 0 is a line above the screen
    USHORT8 room, line, shift;
    BYTE    lines;

    if (row - 1U >= SCREEN_HEIGHT + 7U) {
        return 0;
    }
    if ((USHORT16)aX < LCD_LINE_SIZE) {
        room = LCD_LINE_SIZE - (USHORT8)aX;
        if (aWidth > room) {
            aWidth = room;
        }
        aScreen += (USHORT8)aX;
        _sdkSpriteSkip = 0;
    } else {
        aX = -aX;                               // columns cut off, if it begins on the left of the screen
        if ((USHORT16)aX >= aWidth) {
            return 0;
        }
        _sdkSpriteSkip = (USHORT8)aX;
        aWidth -= (USHORT8)aX;
        if (aWidth > LCD_LINE_SIZE) {
            aWidth = LCD_LINE_SIZE;
        }
    }
    _sdkSpriteWidth = aWidth;

    shift = row & 7;
    line = row >> 3;                            // 1 = first line of the screen
    lines = LINE_UPPER;
    if (!line) {
        lines = LINE_LOWER;
    } else if (shift && line < LCD_LINES) {
        lines = LINE_UPPER | LINE_LOWER;
    }
    _sdkSpriteShift = shift;
    _sdkSpriteLines = lines;
    _sdkSpriteMiddle = aScreen + middles[line];
    return aWidth;
}
#endif


#ifdef L_sdkDrawSprite
// Assembler: the speed of the loop, half the time of C, and it is smaller.
// The shift is a jump into a chain of 7 ADD HL,HL.
static void drawColumns(const BYTE *aDots) __naked {
    aDots;                                      // HL
    __asm
        push    ix
        ex      de, hl                          ; DE = dots
        ld      a, (__sdkSpriteShift)
        ld      c, a
        ld      b, #0
        ld      hl, #shifted
        or      a, a
        sbc     hl, bc                          ; one ADD HL,HL per dot
        push    hl
        pop     ix
        ld      iy, (__sdkSpriteMiddle)
        ld      a, (__sdkSpriteLines)
        ld      c, a
        ld      a, (__sdkSpriteWidth)
        ld      b, a
    column:
        ld      a, (de)
        inc     de
        ld      l, a
        ld      h, #0
        jp      (ix)
        add     hl, hl
        add     hl, hl
        add     hl, hl
        add     hl, hl
        add     hl, hl
        add     hl, hl
        add     hl, hl
    shifted:
        bit     0, c                            ; LINE_UPPER
        jr      z, lower
        ld      a, l
        or      a, -LCD_LINE_SIZE / 2 (iy)
        ld      -LCD_LINE_SIZE / 2 (iy), a
    lower:
        bit     1, c                            ; LINE_LOWER
        jr      z, next
        ld      a, h
        or      a, LCD_LINE_SIZE / 2 (iy)
        ld      LCD_LINE_SIZE / 2 (iy), a
    next:
        inc     iy
        djnz    column
        pop     ix
        ret
    __endasm;
}


void sdkDrawSprite(BYTE *aScreen, const BYTE *aDots, USHORT8 aWidth, SHORT16 aX, SHORT8 aY) {
    if (_sdkClipSprite(aScreen, aWidth, aX, aY)) {
        drawColumns(aDots + _sdkSpriteSkip);
    }
}
#endif


#ifdef L_sdkDrawMaskedSprite
// Assembler: the speed of the loop, less than half the time of C, and it is smaller.
static void drawColumns(const MaskedSpriteColumn *aColumns) __naked {
    aColumns;                                   // HL
    __asm
        push    ix
        ex      de, hl                          ; DE = columns
        ld      a, (__sdkSpriteShift)
        ld      c, a
        ld      b, #0
        ld      hl, #shifted
        or      a, a
        sbc     hl, bc                          ; one ADD HL,HL per dot
        push    hl
        pop     ix
        ld      iy, (__sdkSpriteMiddle)
        ld      a, (__sdkSpriteWidth)
        ld      b, a
    column:
        push    bc
        ld      a, (de)
        inc     de
        call    shift
        ld      c, l                            ; BC = dots
        ld      b, h
        ld      a, (de)
        inc     de
        call    shift                           ; HL = mask
        ld      a, (__sdkSpriteLines)
        rrca                                    ; LINE_UPPER
        jr      nc, lower
        ld      a, l
        cpl
        and     a, -LCD_LINE_SIZE / 2 (iy)
        or      a, c
        ld      -LCD_LINE_SIZE / 2 (iy), a
        ld      a, (__sdkSpriteLines)
        rrca
    lower:
        rrca                                    ; LINE_LOWER
        jr      nc, next
        ld      a, h
        cpl
        and     a, LCD_LINE_SIZE / 2 (iy)
        or      a, b
        ld      LCD_LINE_SIZE / 2 (iy), a
    next:
        inc     iy
        pop     bc
        djnz    column
        pop     ix
        ret

    shift:                                      ; HL = A, shifted
        ld      l, a
        ld      h, #0
        jp      (ix)
        add     hl, hl
        add     hl, hl
        add     hl, hl
        add     hl, hl
        add     hl, hl
        add     hl, hl
        add     hl, hl
    shifted:
        ret
    __endasm;
}


void sdkDrawMaskedSprite(BYTE *aScreen, const MaskedSpriteColumn *aColumns, USHORT8 aWidth, SHORT16 aX, SHORT8 aY) {
    if (_sdkClipSprite(aScreen, aWidth, aX, aY)) {
        drawColumns(aColumns + _sdkSpriteSkip);
    }
}
#endif


#ifdef L_sdkDrawLargeSprite
void sdkDrawLargeSprite(BYTE *aScreen, const BYTE *aDots, USHORT8 aWidth, SHORT16 aX, SHORT8 aY, USHORT8 aStrips) {
    for (; aStrips && aY < SCREEN_HEIGHT; aStrips--, aY += 8, aDots += aWidth) {
        sdkDrawSprite(aScreen, aDots, aWidth, aX, aY);
    }
}
#endif


#ifdef L_sdkDrawLargeMaskedSprite
void sdkDrawLargeMaskedSprite(BYTE *aScreen, const MaskedSpriteColumn *aColumns, USHORT8 aWidth, SHORT16 aX, SHORT8 aY,
                              USHORT8 aStrips) {
    for (; aStrips && aY < SCREEN_HEIGHT; aStrips--, aY += 8, aColumns += aWidth) {
        sdkDrawMaskedSprite(aScreen, aColumns, aWidth, aX, aY);
    }
}
#endif


#ifdef L_sdkIsBoxOverlapping
// Two ranges overlap if the second one begins less than its own size before the first one, and less than
// the size of the first one behind it. As an unsigned number this is one comparison.
#define OVERLAPS(aFrom1, aSize1, aFrom2, aSize2) \
    ((USHORT16)((aFrom2) - (aFrom1) + (aSize2) - 1) < (USHORT16)((aSize1) + (aSize2) - 1))

BOOL sdkIsBoxOverlapping(const BoundingBox *aBox1, const BoundingBox *aBox2) {
    return OVERLAPS(aBox1->x, aBox1->width, aBox2->x, aBox2->width)
        && OVERLAPS(aBox1->y, aBox1->height, aBox2->y, aBox2->height);
}
#endif
