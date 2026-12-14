/*-------------------------------------------------------------------------
;  ROM layer: display
;  (c) spellbound
;
;  Text, screen, status symbols and character set (TR 3.1.1-3.1.2, SH B5).
;  See docs/curated/iocs-display.md. Character mode: 4 lines of 26 columns,
;  X 0-25, Y 0-3. The routines display on one line only.
--------------------------------------------------------------------------*/

#ifndef __pc1600_display_included
#define __pc1600_display_included

#include "../types.h"

#define LCD_LINES           4   // character mode: lines, Y 0-3
#define LCD_COLUMNS         26  // character mode: columns, X 0-25
#define LCD_COLUMNS_WIDE    40  // [SH] columns after LWIDTH with b0 set
#define LCD_LINE_SIZE       156 // bytes of a screen line, one per dot column, b0 = top dot (SAVELCD, LOADLCD)

#define STR_TERM    0           // string end code for PRTASTR

#define CRSR_OFF        0x00    // CRSRSTAT type: off
#define CRSR_UNDERLINE  0x01    // CRSRSTAT type: underline
#define CRSR_SQUARE     0x02    // CRSRSTAT type: blinking square
#define CRSR_SPACE      0x03    // CRSRSTAT type: blinking space

// --- Text ---

// Displays c. TRUE = right most column reached, cursor stays and is off.
BOOL PRTANK(CHAR c);

// Displays aString up to the end code aEnd, which is not shown. Normal matrix only.
// Result: last shown + 1.
const BYTE *PRTASTR(UCHAR aEnd, const BYTE *aString);

// [SH] Displays aString up to &00. Normal matrix only.
void PRTASTR0(const BYTE *aString);

// [SH] PRTBSTR displays aString up to the end code aEnd, &00 is shown as a space.
// PRTBSTR0 displays aString up to &00.
void PRTBSTR(UCHAR aEnd, const BYTE *aString);
void PRTBSTR0(const BYTE *aString);

// Displays aCount spaces from (aX,aY), in character or, with aGraphics, in dot
// coordinates. Result: spaces not shown, 0 = all.
UCHAR ERSSTR(BOOL aGraphics, UCHAR aCount, SHORT16 aX, SHORT16 aY);

// Reverses aCount characters from (x,y). TRUE = success, FALSE = out of range. Cursor off.
// [ROM] #6,83B1: x is checked against 39 in the normal matrix, whatever the line width.
BOOL RVSCHR(UCHAR x, UCHAR y, UCHAR aCount);

// TRUE = success, FALSE = out of range.
BOOL CRSRSET(UCHAR x, UCHAR y);

// Result: X in the high byte, Y in the low byte.
USHORT16 CRSRPOS(void);

// Cursor type CRSR_...
void CRSRSTAT(UCHAR aType);

// Character mode, cursor to (0,0).
void SETANK(void);

// [SH] Line width: aWidth OR &01 = 40 characters, otherwise 26. Home, cursor cleared.
// [RESOLVED] (SH B5 p.18) [ROM] #6,8344 clears A (home, #6,8321) before AND 01: always 26 characters.
void LWIDTH(UCHAR aWidth);

// --- Screen ---

// Clears the screen, cursor off. [SH] Status symbols stay.
void CLS(void);

// LCD on (TRUE) or off.
void BSPCTR(BOOL aOn);

// Scroll up or down, clear the new line, cursor off.
void UPSCRL(void);
void DWNSCRL(void);

// Insert a blank line, clear a line. aLine 0-3.
void INS1LN(UCHAR aLine);
void ERS1LN(UCHAR aLine);

// Save or load one screen line, LCD_LINE_SIZE bytes.
void SAVELCD(UCHAR aLine, BYTE *aBuffer);
void LOADLCD(UCHAR aLine, const BYTE *aBuffer);

// --- Status symbols ---

// Status symbol bits per set, for SMBLREAD, SMBLSET, STATSYMGET and STATSYMSET, TR 3.1.1 p.18,
// SH B5 p.16. Symbol names as on the LCD.
#define SMBL0_DEF       0x80    // set 0
#define SMBL0_I         0x40
#define SMBL0_II        0x20
#define SMBL0_III       0x10
#define SMBL0_SMALL     0x08
#define SMBL0_SHIFT     0x02
#define SMBL0_BUSY      0x01
#define SMBL1_RUN       0x40    // set 1
#define SMBL1_PRO       0x20
#define SMBL1_RESERVE   0x10
#define SMBL1_RAD       0x04
#define SMBL1_G         0x02
#define SMBL1_DE        0x01
#define SMBL2_KBII      0x80    // set 2
#define SMBL2_S         0x08
#define SMBL2_CTRL      0x02
#define SMBL2_BATT      0x01    // low battery

// [SH] LCD line of each set, for STATSYMGET and STATSYMSET.
#define SMBL0_LINE      7
#define SMBL1_LINE      6
#define SMBL2_LINE      4

// Set 0-2, bits SMBLn_...
UCHAR SMBLREAD(UCHAR aSet);
void SMBLSET(UCHAR aSet, UCHAR aBits);

// [SH] By LCD line SMBLn_LINE, bits SMBLn_...
UCHAR STATSYMGET(UCHAR aLine);
void STATSYMSET(UCHAR aLine, UCHAR aBits);

// --- Character set ---

// 0 = PC-1600, 1 = PC-1500 character set.
void CGMODE(UCHAR aMode);

// [SH] Table for codes &80-&FF, 6 bytes per character, address above &8000. aTable 0 = normal
// table. [ROM] #6,898A loses the bank, the wrapper writes UPACGB itself.
void CGSET80(UCHAR aBank, const BYTE *aTable);

// [SH] Normal table for codes &80-&FF.
void CGNORM80(void);

#endif
