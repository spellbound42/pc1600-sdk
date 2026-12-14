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


#ifdef L_sdkLoadLcdLine
void sdkLoadLcdLine(USHORT8 aLine, const BYTE *aColumns) {
    UCHAR   top = PEEK8(DSPLPTR);
    UCHAR   page = LCD_SET_PAGE | ((aLine + top) & 0x07);
    UCHAR   pageRight = LCD_SET_PAGE | ((aLine + LCD_LINES + top) & 0x07);
    UCHAR   saved = PEEK8(LCDWK2);
    UCHAR   n;

    POKE8(LCDWK2, saved | LCDWK2_NO_IRQ);

    WAIT_I();
    PORT_LCD1_CMD = page;
    WAIT_I();
    PORT_LCD1_CMD = LCD_SET_COLUMN;
    for (n = LCD_HALF; n; n--) {
        WAIT_I();
        PORT_LCD1_DATA = *aColumns++;
    }

    WAIT_II();
    PORT_LCD2_CMD = page;
    WAIT_II();
    PORT_LCD2_CMD = LCD_SET_COLUMN;
    for (n = LCD_HALF; n; n--) {
        WAIT_II();
        PORT_LCD2_DATA = *aColumns++;
    }

    WAIT_I();
    PORT_LCD1_CMD = pageRight;
    WAIT_I();
    PORT_LCD1_CMD = LCD_SET_COLUMN;
    for (n = LCD_LINE_SIZE - 2 * LCD_HALF; n; n--) {
        WAIT_I();
        PORT_LCD1_DATA = *aColumns++;
    }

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
