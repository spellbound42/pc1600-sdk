/*-------------------------------------------------------------------------
;  SDK test suite: stub of util/lcd
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

BYTE screen[LCD_LINES][LCD_LINE_SIZE];     // the screen of sdkLoadLcd, found by its address

// buf: a screen line (LCD_LINE_SIZE bytes) at 0
void call_sdkLoadLcdLine(void) { sdkLoadLcdLine(ARG_BYTE(0), BUF); }
void call_sdkLoadLcd(void)     { sdkLoadLcd(&screen[0][0], ARG_BYTE(0)); }
void call_sdkLoadLcdWindow(void) { sdkLoadLcdWindow(&screen[0][0], ARG_BYTE(0), ARG_BYTE(1), ARG_BYTE(2)); }

// The interrupt samples LCDWK2_NO_IRQ during the writes: user interrupt 2 counts
UCHAR locked;       // samples with LCDWK2_NO_IRQ set
UCHAR unlocked;     // samples without

static void sample(void) __naked {
    __asm
        ld      a, (LCDWK2)
        and     a, #LCDWK2_NO_IRQ
        jr      Z, 00001$
        ld      a, (_locked)
        inc     a
        ld      (_locked), a
        ret
00001$:
        ld      a, (_unlocked)
        inc     a
        ld      (_unlocked), a
        ret
    __endasm;
}

// The whole screen args[0] times, args[1]: 1 = by sdkLoadLcdWindow. User interrupt 2 samples meanwhile
void call_loadLcdRepeated(void) {
    UCHAR mask = PEEK8(USRINT2_MASK);
    UCHAR n;

    POKE8(USRINT2_BANK, USRINT_ACTIVE);
    POKE16(USRINT2_ADDR, (USHORT16)sample);
    POKE8(USRINT2_MASK, mask | USRINT2_ON);
    for (n = ARG_BYTE(0); n; n--) {
        if (ARG_BYTE(1)) {
            sdkLoadLcdWindow(&screen[0][0], LCD_ALL_LINES, 0, LCD_LINE_SIZE);
        } else {
            sdkLoadLcd(&screen[0][0], LCD_ALL_LINES);
        }
    }
    POKE8(USRINT2_MASK, mask);
}

// setup and checks
void call_LOADLCD(void)        { LOADLCD(ARG_BYTE(0), BUF); }
void call_SAVELCD(void)        { SAVELCD(ARG_BYTE(0), BUF); }
void call_CLS(void)            { CLS(); }
void call_UPSCRL(void)         { UPSCRL(); }

void main(void) {
    agentRun();
}
