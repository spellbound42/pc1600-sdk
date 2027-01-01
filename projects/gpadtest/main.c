/*-------------------------------------------------------------------------
;  GPADTEST - shows the state of a gamepad on the MEP r4
;  (c) spellbound
;
;  Start with CALL &D000, end with BREAK on the PC-1600. Needs a MEP r4 with
;  software 7.1 or newer. Shows both sticks as circles with a marker, the
;  analog triggers as bars, D-pad and buttons as toggles and the bits of the
;  joystick port in a row.
;
;  The program draws into a screen buffer of its own and writes it to the LCD
;  directly, only when the state changed: the ROM graphics would add latency.
--------------------------------------------------------------------------*/

#include <string.h>
#include "PC1600.h"

// screen
#define STICK_R         15          // radius of the stick circles
#define LSTICK_X        15          // middle of the left circle
#define RSTICK_X        140         // middle of the right circle
#define STICK_Y         15
#define AXIS_DOTS       2           // dots per step of a stick axis or a trigger

#define TL2_X           34          // trigger bars: frame of 5 x 32 dots
#define TR2_X           117
#define BAR_W           5

#define CELL            5           // D-pad and the four buttons: boxes of 5 x 5 dots
#define DPAD_X          50          // middle box of the D-pad cross (not drawn)
#define BUTTONS_X       101         // middle box of the button diamond (not drawn)
#define CROSS_Y         13
#define CROSS_STEP      6           // distance of the boxes from the middle

#define SHOULDER_W      9           // TL, TR and START: boxes of 9 x 4 dots
#define SHOULDER_H      4
#define TL_X            41
#define TR_X            106
#define START_X         73
#define START_Y         7

#define BITS_X          77          // the bits of port &92: boxes of 3 x 4 dots, b0 at the left
#define BITS_Y          27
#define BIT_STEP        4
#define BIT_H           4

static BYTE         background[LCD_LINES][LCD_LINE_SIZE];
static BYTE         screen[LCD_LINES][LCD_LINE_SIZE];
static GamepadState shown;


static void setDot(UCHAR aX, UCHAR aY) {
    screen[aY >> 3][aX] |= (BYTE)(1 << (aY & 7));
}


static void fillBox(UCHAR aX, UCHAR aY, UCHAR aW, UCHAR aH) {
    UCHAR   x, y;

    for (x = aX; x < aX + aW; x++) {
        for (y = aY; y < aY + aH; y++) {
            setDot(x, y);
        }
    }
}


static void frameBox(UCHAR aX, UCHAR aY, UCHAR aW, UCHAR aH) {
    UCHAR   i;

    for (i = 0; i < aW; i++) {
        setDot(aX + i, aY);
        setDot(aX + i, aY + aH - 1);
    }
    for (i = 1; i < aH - 1; i++) {
        setDot(aX, aY + i);
        setDot(aX + aW - 1, aY + i);
    }
}


// A box filled when aOn, else only its frame.
static void toggle(UCHAR aX, UCHAR aY, UCHAR aW, UCHAR aH, UCHAR aOn) {
    if (aOn) {
        fillBox(aX, aY, aW, aH);
    } else {
        frameBox(aX, aY, aW, aH);
    }
}


static void circle(UCHAR aX, UCHAR aY, UCHAR aR) {
    signed char x = (signed char)aR, y = 0, error = 1 - (signed char)aR;

    while (x >= y) {
        setDot(aX + x, aY + y);
        setDot(aX + y, aY + x);
        setDot(aX - y, aY + x);
        setDot(aX - x, aY + y);
        setDot(aX - x, aY - y);
        setDot(aX - y, aY - x);
        setDot(aX + y, aY - x);
        setDot(aX + x, aY - y);
        y++;
        if (error < 0) {
            error += 2 * y + 1;
        } else {
            x--;
            error += 2 * (y - x) + 1;
        }
    }
}


// Font of 3 x 5 dots, only the letters of the labels. One byte per column, b0 = top dot.
static const BYTE *glyph(CHAR c) {
    static const BYTE font[][3] = {
        {0x1E, 0x05, 0x1E},     // A
        {0x1F, 0x11, 0x0E},     // D
        {0x1F, 0x11, 0x1D},     // G
        {0x11, 0x1F, 0x11},     // I
        {0x1F, 0x10, 0x10},     // L
        {0x1F, 0x05, 0x1A},     // R
        {0x17, 0x15, 0x1D},     // S
        {0x01, 0x1F, 0x01},     // T
    };
    static const CHAR letters[] = "ADGILRST";
    const CHAR  *found = strchr(letters, c);

    return found ? font[found - letters] : NULL;
}


static void label(UCHAR aX, UCHAR aY, const CHAR *aText) {
    const BYTE  *columns;
    UCHAR       i, row;

    for (; *aText; aText++, aX += 4) {
        columns = glyph(*aText);
        for (i = 0; columns && i < 3; i++) {
            for (row = 0; row < 5; row++) {
                if (columns[i] & (1 << row)) {
                    setDot(aX + i, aY + row);
                }
            }
        }
    }
}


static void drawBackground(void) {
    memset(screen, 0, sizeof screen);
    circle(LSTICK_X, STICK_Y, STICK_R);
    circle(RSTICK_X, STICK_Y, STICK_R);
    frameBox(TL2_X, 0, BAR_W, 32);
    frameBox(TR2_X, 0, BAR_W, 32);
    label(TL_X + SHOULDER_W + 2, 0, "TL");
    label(TR_X - 9, 0, "TR");
    label(START_X - 5, 0, "START");
    label(BITS_X - 29, BITS_Y - 1, "DIGITAL");     // with the bits in the middle between the bars
    memcpy(background, screen, sizeof background);
}


static UCHAR axis(UCHAR aValue) {
    if (aValue < GP_AXIS_MIN) {
        return GP_AXIS_MIN;
    }
    return aValue > GP_AXIS_MAX ? GP_AXIS_MAX : aValue;
}


// A cross in the middle of the circle, a 3 x 3 marker at the position of the stick.
static void drawStick(UCHAR aX, UCHAR aStickX, UCHAR aStickY) {
    setDot(aX - 2, STICK_Y);
    setDot(aX + 2, STICK_Y);
    setDot(aX, STICK_Y - 2);
    setDot(aX, STICK_Y + 2);
    fillBox(aX - 1 + (axis(aStickX) - GP_AXIS_MIDDLE) * AXIS_DOTS,
            STICK_Y - 1 + (axis(aStickY) - GP_AXIS_MIDDLE) * AXIS_DOTS, 3, 3);
}


// Filled from below, inside the frame.
static void drawTrigger(UCHAR aX, UCHAR aValue) {
    UCHAR   height = (aValue > GP_TRIGGER_MAX ? GP_TRIGGER_MAX : aValue) * AXIS_DOTS;

    if (height) {
        fillBox(aX + 1, 31 - height, BAR_W - 2, height);
    }
}


// Four boxes around the middle: up, left, right, down.
static void drawCross(UCHAR aX, UCHAR aUp, UCHAR aLeft, UCHAR aRight, UCHAR aDown) {
    toggle(aX, CROSS_Y - CROSS_STEP, CELL, CELL, aUp);
    toggle(aX - CROSS_STEP, CROSS_Y, CELL, CELL, aLeft);
    toggle(aX + CROSS_STEP, CROSS_Y, CELL, CELL, aRight);
    toggle(aX, CROSS_Y + CROSS_STEP, CELL, CELL, aDown);
}


static void drawFrame(const GamepadState *aState) {
    UCHAR   i;

    memcpy(screen, background, sizeof screen);
    drawStick(LSTICK_X, aState->leftX, aState->leftY);
    drawStick(RSTICK_X, aState->rightX, aState->rightY);
    drawTrigger(TL2_X, aState->tl2);
    drawTrigger(TR2_X, aState->tr2);
    drawCross(DPAD_X, aState->dpad & GP_UP, aState->dpad & GP_LEFT, aState->dpad & GP_RIGHT,
              aState->dpad & GP_DOWN);
    drawCross(BUTTONS_X, aState->buttons & GP_NORTH, aState->buttons & GP_WEST, aState->buttons & GP_EAST,
              aState->buttons & GP_SOUTH);
    toggle(TL_X, 0, SHOULDER_W, SHOULDER_H, aState->buttons & GP_TL);
    toggle(TR_X, 0, SHOULDER_W, SHOULDER_H, aState->buttons & GP_TR);
    toggle(START_X, START_Y, SHOULDER_W, SHOULDER_H, aState->buttons & GP_START);
    for (i = 0; i < 8; i++) {
        toggle(BITS_X + i * BIT_STEP, BITS_Y, 3, BIT_H, aState->joystick & (1 << i));
    }
    sdkLoadLcd(&screen[0][0], LCD_ALL_LINES);
}


static void run(void) {
    GamepadState    state;

    drawBackground();
    memset(&shown, 0xFF, sizeof shown);     // no real state: the first one is drawn
    while (KEYDIRECT() != KEY_BREAK) {
        sdkReadGamepad(&state);
        if (memcmp(&state, &shown, sizeof state) != 0) {
            drawFrame(&state);
            shown = state;
        }
    }
}


void main(void) {
    // ENTER of the CALL must not count
    sdkWaitKeyRelease();
    sdkClearScreen();
    if (!sdkDetectGamepad()) {
        sdkPrintLine(0, "No gamepad ports found.");
        sdkPrintLine(1, "Needs MEP r4, software 7.1");
        sdkPrintLine(3, "Press any key");
        sdkWaitKeyPress(NULL);
    } else {
        run();
    }
    // keys pressed so far must not reach the BASIC prompt
    sdkWaitKeyRelease();
    sdkClearScreen();
}
