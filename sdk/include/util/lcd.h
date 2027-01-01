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

#ifndef __sdk_util_lcd_included
#define __sdk_util_lcd_included

#include "../types.h"

#define LCD_ALL_LINES   0x0F    // sdkLoadLcd, sdkLoadLcdWindow: lines 0-3

// Writes aColumns, LCD_LINE_SIZE bytes, to the text line aLine (0-3), as LOADLCD does.
// Replaces LOADLCD: a whole screen takes 13 to 14 instead of 31 ms in the emulator, as both drivers are
// written in turn. Written one after the other it was 25 instead of 36 ms on the hardware.
// Sets LCDWK2_NO_IRQ meanwhile, so the interrupt leaves the LCD alone, and restores LCDWK2.
void sdkLoadLcdLine(USHORT8 aLine, const BYTE *aColumns);

// Writes the lines of aScreen (LCD_LINES x LCD_LINE_SIZE bytes) whose bit is set in aLines,
// b0 = line 0 ... b3 = line 3, by sdkLoadLcdLine. LCD_ALL_LINES writes the whole screen.
void sdkLoadLcd(const BYTE *aScreen, BYTE aLines);

// As sdkLoadLcd, but only aWidth columns from column aX on, for programs that change a part of the
// screen: 64 columns of all lines take about 10 ms in the emulator. The drivers are written one after
// the other, so a window of more than about 90 columns takes longer than sdkLoadLcd for the same lines. aScreen is the begin of the whole screen, not of the window.
// The window must fit into the screen (aX + aWidth <= LCD_LINE_SIZE), this is not checked.
void sdkLoadLcdWindow(const BYTE *aScreen, BYTE aLines, USHORT8 aX, USHORT8 aWidth);

#endif
