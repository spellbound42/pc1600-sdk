/*-------------------------------------------------------------------------
;  util layer: fast output of screen lines to the LCD
;  (c) spellbound
;
;  The screen is a buffer of the caller: LCD_LINES lines of LCD_LINE_SIZE
;  bytes, one byte per dot column, b0 = top dot, as SAVELCD and LOADLCD use it.
;  The functions write the LCD drivers (HD61102) directly over their ports.
;  They follow the display start line of the ROM (DSPLPTR), so text of the
;  ROM and these lines share the screen. The ROM output does not know the
;  buffer: after text of the ROM, write its lines again where they matter.
--------------------------------------------------------------------------*/

#ifndef __pc1600_util_lcd_included
#define __pc1600_util_lcd_included

#include "../types.h"

#define LCD_ALL_LINES   0x0F    // sdkLoadLcd: lines 0-3

// Writes aColumns, LCD_LINE_SIZE bytes, to the text line aLine (0-3), as LOADLCD does.
// Replaces LOADLCD: a whole screen takes 25 instead of 36 ms on the hardware.
// Sets LCDWK2_NO_IRQ meanwhile, so the interrupt leaves the LCD alone, and restores LCDWK2.
void sdkLoadLcdLine(USHORT8 aLine, const BYTE *aColumns);

// Writes the lines of aScreen (LCD_LINES x LCD_LINE_SIZE bytes) whose bit is set in aLines,
// b0 = line 0 ... b3 = line 3, by sdkLoadLcdLine. LCD_ALL_LINES writes the whole screen.
void sdkLoadLcd(const BYTE *aScreen, BYTE aLines);

#endif
