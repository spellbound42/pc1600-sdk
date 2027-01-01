/*-------------------------------------------------------------------------
;  util layer: fast output of screen lines to the LCD
;  (c) spellbound
;
;  A text line of the LCD is made of three pieces of LCD RAM:
;    x   0-63   driver I,  page n
;    x  64-127  driver II, page n
;    x 128-155  driver I,  page n+4
;  n is the line plus the display start line of the ROM, modulo 8.
--------------------------------------------------------------------------*/

#include "PC1600.h"

#define LCD_BUSY        0x80    // status: busy
#define LCD_SET_PAGE    0xB8    // command: page 0-7
#define LCD_SET_COLUMN  0x40    // command: column 0-63
#define LCD_HALF        64      // columns of one driver

#define WAIT_I()    while (PORT_LCD1_STAT & LCD_BUSY)
#define WAIT_II()   while (PORT_LCD2_STAT & LCD_BUSY)


const BYTE *_sdkOutLcd1(const BYTE *aColumns, USHORT8 aCount);
const BYTE *_sdkOutLcd2(const BYTE *aColumns, USHORT8 aCount);
void _sdkOutLcdBoth(const BYTE *aColumns);


#ifdef L__sdkOutLcd1
// Writes aCount (1-64) columns to driver I, returns the pointer behind them.
// Assembler: the speed of the inner loop.
const BYTE *_sdkOutLcd1(const BYTE *aColumns, USHORT8 aCount) __naked {
    aColumns; aCount;                       // HL, one byte on the stack
    __asm
        pop     de                          ; return address
        dec     sp
        pop     bc                          ; B = aCount
        push    de
    out1:
        in      a, (_PORT_LCD1_STAT)
        rla
        jr      c, out1                     ; busy
        ld      a, (hl)
        out     (_PORT_LCD1_DATA), a
        inc     hl
        djnz    out1
        ex      de, hl                      ; result in DE
        ret
    __endasm;
}
#endif


#ifdef L__sdkOutLcd2
// Writes aCount (1-64) columns to driver II, returns the pointer behind them.
// Assembler: the speed of the inner loop.
const BYTE *_sdkOutLcd2(const BYTE *aColumns, USHORT8 aCount) __naked {
    aColumns; aCount;                       // HL, one byte on the stack
    __asm
        pop     de                          ; return address
        dec     sp
        pop     bc                          ; B = aCount
        push    de
    out2:
        in      a, (_PORT_LCD2_STAT)
        rla
        jr      c, out2                     ; busy
        ld      a, (hl)
        out     (_PORT_LCD2_DATA), a
        inc     hl
        djnz    out2
        ex      de, hl                      ; result in DE
        ret
    __endasm;
}
#endif


#ifdef L__sdkOutLcdBoth
// Writes 2 * LCD_HALF columns, the first half to driver I, the second to driver II.
// Assembler: the speed. A driver is busy for a while after each byte, longer than the loop takes.
// So both get their bytes in turn, and one works while the other is written.
void _sdkOutLcdBoth(const BYTE *aColumns) __naked {
    aColumns;                               // HL
    __asm
        ld      e, l
        ld      d, h
        ld      bc, #LCD_HALF
        add     hl, bc
        ex      de, hl                      ; HL = columns of I, DE = of II
        ld      b, c
    both1:
        in      a, (_PORT_LCD1_STAT)
        rla
        jr      c, both1                    ; busy
        ld      a, (hl)
        out     (_PORT_LCD1_DATA), a
        inc     hl
    both2:
        in      a, (_PORT_LCD2_STAT)
        rla
        jr      c, both2
        ld      a, (de)
        out     (_PORT_LCD2_DATA), a
        inc     de
        djnz    both1
        ret
    __endasm;
}
#endif


#ifdef L_sdkLoadLcdLine
void sdkLoadLcdLine(USHORT8 aLine, const BYTE *aColumns) {
    UCHAR   page = aLine + PEEK8(DSPLPTR);
    UCHAR   saved = PEEK8(LCDWK2);

    POKE8(LCDWK2, saved | LCDWK2_NO_IRQ);

    WAIT_I();
    PORT_LCD1_CMD = LCD_SET_PAGE | (page & 0x07);
    WAIT_II();
    PORT_LCD2_CMD = LCD_SET_PAGE | (page & 0x07);
    WAIT_I();
    PORT_LCD1_CMD = LCD_SET_COLUMN;
    WAIT_II();
    PORT_LCD2_CMD = LCD_SET_COLUMN;
    _sdkOutLcdBoth(aColumns);

    WAIT_I();
    PORT_LCD1_CMD = LCD_SET_PAGE | ((page + LCD_LINES) & 0x07);
    WAIT_I();
    PORT_LCD1_CMD = LCD_SET_COLUMN;
    _sdkOutLcd1(aColumns + 2 * LCD_HALF, LCD_LINE_SIZE - 2 * LCD_HALF);

    POKE8(LCDWK2, saved);
}
#endif


#ifdef L_sdkLoadLcd
void sdkLoadLcd(const BYTE *aScreen, BYTE aLines) {
    USHORT8 line;

    for (line = 0; line < LCD_LINES; line++, aScreen += LCD_LINE_SIZE) {
        if (aLines & (1 << line)) {
            sdkLoadLcdLine(line, aScreen);
        }
    }
}
#endif


#ifdef L_sdkLoadLcdWindow
void sdkLoadLcdWindow(const BYTE *aScreen, BYTE aLines, USHORT8 aX, USHORT8 aWidth) {
    UCHAR   saved = PEEK8(LCDWK2);
    USHORT8 line, x, left, count;
    UCHAR   page;
    const BYTE *column;

    POKE8(LCDWK2, saved | LCDWK2_NO_IRQ);
    for (line = 0; line < LCD_LINES; line++, aScreen += LCD_LINE_SIZE, aLines >>= 1) {
        if (!(aLines & 1)) {
            continue;
        }
        page = line + PEEK8(DSPLPTR);
        column = aScreen + aX;
        // one piece per driver and page
        for (x = aX, left = aWidth; left; x += count, left -= count) {
            count = LCD_HALF - (x & (LCD_HALF - 1));
            if (count > left) {
                count = left;
            }
            if (x >= LCD_HALF && x < 2 * LCD_HALF) {
                WAIT_II();
                PORT_LCD2_CMD = LCD_SET_PAGE | (page & 0x07);
                WAIT_II();
                PORT_LCD2_CMD = LCD_SET_COLUMN | (x & (LCD_HALF - 1));
                column = _sdkOutLcd2(column, count);
            } else {
                WAIT_I();
                PORT_LCD1_CMD = LCD_SET_PAGE | ((x < LCD_HALF ? page : page + LCD_LINES) & 0x07);
                WAIT_I();
                PORT_LCD1_CMD = LCD_SET_COLUMN | (x & (LCD_HALF - 1));
                column = _sdkOutLcd1(column, count);
            }
        }
    }
    POKE8(LCDWK2, saved);
}
#endif
