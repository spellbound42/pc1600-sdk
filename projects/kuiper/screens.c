/*-------------------------------------------------------------------------
;  KUIPER BELT: the screens that wait for a key
;  (c) spellbound
--------------------------------------------------------------------------*/

#include <string.h>
#include "engine2d/breakable.h"
#include "journey.h"
#include "pictures.h"
#include "screens.h"

// One table for all screens, each takes it from its entry on.
static const GamepadToKey startPageButtons[] = {
    {CTL_RIGHT, KEY_RIGHT},
    {CTL_LEFT, KEY_LEFT},
    {CTL_WEST | CTL_NORTH, KEY_SPACE},      // where any key goes on. The start page ignores SPACE
    {CTL_EAST | CTL_TL | CTL_START, KEY_BREAK},
    {CTL_SOUTH | CTL_TR, KEY_ENTER},
    {0}
};
#define anyButton       (&startPageButtons[2])
#define pageButtons     (&startPageButtons[3])
static const UCHAR pageKeys[] = {KEY_ENTER, KEY_BREAK, KEY_NONE};
#define noKeys          (&pageKeys[2])

// Not 0: the screen buffer still holds the title picture. const puts it behind the code, where the start does
// not clear it: it lasts as long as the program is in memory. volatile: the compiler must not take it for 1.
static const volatile UCHAR titleThere = 1;

CHAR *setText(CHAR *aDest, const CHAR *aText) {
    while (*aText) {
        *aDest++ = *aText++;
    }
    *aDest = 0;
    return aDest;
}

void setStageText(CHAR *aDest, const CHAR *aBefore, UCHAR aStage) {
    const Stage *stage = &stages[aStage];
    CHAR    *dest = setText(setText(setText(aDest, aBefore), stage->name), " ");

    setText(sdkUshortToDec(dest, stage->distance, 2) + 2, " AU");
}

// Adds a text and a number of 5 digits
static CHAR *putValue(CHAR *aDest, const CHAR *aText, USHORT16 aValue) {
    return sdkUshortToDec(setText(aDest, aText), aValue, DEC_USHORT_DIGITS) + DEC_USHORT_DIGITS;
}

void setBestText(CHAR *aDest, USHORT16 aBest) {
    putValue(putValue(aDest, "Score ", sdkScore), "   Best ", aBest);
}

void setShipsText(CHAR *aDest, UCHAR aShips, UCHAR aNew) {
    CHAR    *dest = setText(putValue(aDest, "Score ", sdkScore), "   Ships ");

    *dest++ = '0' + aShips;
    if (aNew) {
        *dest++ = '+';
        *dest++ = '0' + aNew;
    }
    *dest = 0;
}

void playFanfare(void) {
    // G C E G, E G. Tone and duration of SOUT, the duration in fourths: 0.16 s each, at last 0.8 s
    static const UCHAR notes[][2] = {{143, 16}, {105, 21}, {82, 26}, {68, 31}, {82, 26}, {68, 157}, {0}};
    const UCHAR *note;

    if (!IS_SOUND_OFF) {
        for (note = notes[0]; *note; note += 2) {
            SOUT(note[0], (USHORT16)note[1] << 2);
        }
    }
}

// The player may still be firing or thrusting, so keys and buttons have no effect for the first second.
static UCHAR waitAfterGame(const UCHAR *aKeys, const GamepadToKey *aButtons) {
    sdkWaitInput(noKeys, NULL, TRUE, TICKS_PER_SECOND);
    return sdkWaitInput(aKeys, aButtons, TRUE, WAIT_NO_LIMIT);
}

UCHAR waitInPause(void) {
    return waitAfterGame(NULL, anyButton);
}

// The heading is reversed, in the middle.
static void drawPage(const CHAR *aHeading, const CHAR *aLastLine) {
    sdkStopSounds();
    sdkClearScreen();
    CRSRSET((LCD_COLUMNS - (UCHAR)strlen(aHeading)) >> 1, 0);
    PRTASTR(STR_TERM, (const BYTE *)aHeading);
    RVSCHR(0, 0, LCD_COLUMNS);
    sdkPrintLine(1, TEXT1);
    sdkPrintLine(2, TEXT2);
    sdkPrintLine(3, aLastLine);
}

UCHAR showPage(const CHAR *aHeading) {
    drawPage(aHeading, "Press ENTER");
    return waitAfterGame(pageKeys, pageButtons);
}

UCHAR showStartPage(UCHAR aStage, USHORT16 aBest, BOOL aGodMode) {
    // The cursor keys, the character set has no such arrows.
    static const BYTE arrows[] = {0x08, 0x1C, 0x3E, 0x7F, 0x00, 0x00, 0x00, 0x7F, 0x3E, 0x1C, 0x08};

    if (titleThere) {
        sdkLoadLcd(&screen[0][0], LCD_ALL_LINES);
        if (sdkWaitInput(NULL, anyButton, TRUE, WAIT_NO_LIMIT) == KEY_BREAK) {
            return KEY_BREAK;
        }
        *(volatile UCHAR *)&titleThere = 0;
    }
    setStageText(TEXT1, "Stage:   ", aStage);
    setText(putValue(TEXT2, "Best ", aBest), "   Start:ENTER");
    drawPage(aGodMode ? "GOD MODE" : "KUIPER BELT",
             IS_SOUND_OFF ? "Pause:P Sound:S End:BREAK" : "Pause:P Mute:S End:BREAK");
    SAVELCD(1, screen[1]);
    memcpy(&screen[1][6 * 6], arrows, sizeof arrows);
    LOADLCD(1, screen[1]);
    return sdkWaitInput(NULL, startPageButtons, TRUE, WAIT_NO_LIMIT);
}
