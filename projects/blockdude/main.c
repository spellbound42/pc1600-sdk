/*-------------------------------------------------------------------------
;  Block Dude for the SHARP PC-1600
;  Original game by Brandon Sterner, port by spellbound
;
;  Screens: title, level select, game, congratulations. BREAK on the title
;  goes back to BASIC. The highest unlocked level is kept as long as the
;  program stays in memory; passwords unlock levels after a new load.
--------------------------------------------------------------------------*/

#include "PC1600.h"
#include "levels.h"
#include "tiles.h"
#include "game.h"
#include "password.h"

#define LINE_CHARS      27      // a text line and its end
#define KEY_P           'P'

// The gamepad on the title, where any key goes on, and in the level select. A page after a level takes the end of
// the second table.
static const GamepadToKey anyButton[] = {
    {CTL_EAST | CTL_TL | CTL_START, KEY_BREAK},
    {CTL_SOUTH | CTL_TR | CTL_WEST | CTL_NORTH, KEY_ENTER},
    {0}
};
static const GamepadToKey selectButtons[] = {
    {CTL_LEFT, KEY_LEFT},
    {CTL_RIGHT, KEY_RIGHT},
    {CTL_UP, KEY_UP},
    {CTL_DOWN, KEY_DOWN},
    {CTL_SOUTH | CTL_TR, KEY_ENTER},
    {CTL_EAST | CTL_TL | CTL_START, KEY_BREAK},
    {0}
};
#define pageButtons     (&selectButtons[4])
static const UCHAR pageKeys[] = {KEY_ENTER, KEY_BREAK, KEY_NONE};

static UCHAR    level;              // selected or current level, 0-based

// Highest unlocked level. In the code area, not in DATA: the start code clears DATA at each
// CALL, the code area keeps the value as long as the program stays in memory.
static volatile const UCHAR unlocked = 0;
#define lastLevel   (*(volatile UCHAR *)&unlocked)

// Writes aNumber (1-99) without leading zero to aText, returns the position behind it.
static CHAR *putNumber(CHAR *aText, UCHAR aNumber) {
    if (aNumber >= 10) {
        *aText++ = '0' + aNumber / 10;
    }
    *aText++ = '0' + aNumber % 10;
    return aText;
}


// Copies aText to aDest, returns the position behind it.
static CHAR *putText(CHAR *aDest, const CHAR *aText) {
    while (*aText) {
        *aDest++ = *aText++;
    }
    return aDest;
}


static void showText(const CHAR *aLine0, const CHAR *aLine1, const CHAR *aLine2, const CHAR *aLine3) {
    sdkClearScreen();
    sdkPrintLine(0, aLine0);
    sdkPrintLine(1, aLine1);
    sdkPrintLine(2, aLine2);
    sdkPrintLine(3, aLine3);
}


// FALSE: BREAK, quit.
static BOOL title(void) {
    showText("     Block Dude 1600", " Orig. by Brandon Sterner", "    Port by spellbound",
             "      Press any key");
    return sdkWaitInput(NULL, anyButton, TRUE, WAIT_NO_LIMIT) != KEY_BREAK;
}


// Waits for ENTER or BREAK, or a button for them. The player may still be walking: no other key skips the screen, and
// what is held does not count. FALSE: BREAK.
static BOOL waitEnter(void) {
    return sdkWaitInput(pageKeys, pageButtons, TRUE, WAIT_NO_LIMIT) == KEY_ENTER;
}


// Between two levels: the level done and the next one, aLevel 0-based. aNew: the next level is
// unlocked just now, its password is shown. FALSE: BREAK.
static BOOL levelDone(UCHAR aLevel, BOOL aNew) {
    CHAR    done[LINE_CHARS];
    CHAR    next[LINE_CHARS];
    CHAR    password[LINE_CHARS];

    *putText(putNumber(putText(done, "      Level "), aLevel + 1), " done!") = 0;
    *putNumber(putText(next, "      Enter Level "), aLevel + 2) = 0;
    password[0] = 0;
    if (aNew) {
        passwordText(aLevel + 1, putText(password, "      Password: "));
    }
    showText(done, next, password, "       Press ENTER");
    return waitEnter();
}


static void congratulations(void) {
    showText("", "     CONGRATULATIONS!", " You completed all levels", "       Press ENTER");
    waitEnter();
}


// The left 2 characters of the level select: "Lv" and the level number, 2 digits.
static void showNumber(void) {
    CHAR    number[3];

    number[0] = '0' + (level + 1) / 10;
    number[1] = '0' + (level + 1) % 10;
    number[2] = 0;
    CRSRSET(0, 0);
    PRTASTR(STR_TERM, (const BYTE *)"Lv");
    CRSRSET(0, 1);
    PRTASTR(STR_TERM, (const BYTE *)number);
}


// Password input in line 3 of the level select: A-Z, BS deletes a letter, CL all, ENTER checks,
// BREAK cancels. A
// valid password unlocks its level, if it is higher, and selects it.
static void enterPassword(void) {
    CHAR    text[PASSWORD_MAX + 1];
    CHAR    line[LINE_CHARS];
    CHAR    *end;
    UCHAR   n = 0;
    UCHAR   key, found;

    for (;;) {
        text[n] = 0;
        end = putText(putText(line, "Password: "), text);
        if (n < PASSWORD_MAX) {
            *end++ = '_';
        }
        *end = 0;
        sdkPrintLine(3, line);

        key = sdkWaitKeyPress(NULL);
        if (key == KEY_BREAK) {
            break;
        }
        if (key == KEY_ENTER) {
            found = passwordLevel(text);
            if (found == PASSWORD_NONE) {
                sdkPrintLine(3, "Invalid password");
                sdkWaitKeyDown(TICKS_PER_SECOND);
            } else {
                if (found > lastLevel) {
                    lastLevel = found;
                }
                level = found;
            }
            break;
        }
        if (key == KEY_BS) {
            if (n > 0) {
                n--;
            }
        } else if (key == KEY_CL) {
            n = 0;
        } else if (key >= 'A' && key <= 'Z' && n < PASSWORD_MAX) {
            text[n++] = key;
        }
    }
    tilesReset();                   // line 3 was written by the ROM
    gamePreview(level);
}


// TRUE: start the selected level, FALSE: BREAK, back to the title.
static BOOL selectLevel(void) {
    UCHAR   key;

    tilesReset();
    gamePreview(level);
    for (;;) {
        showNumber();
        key = sdkWaitInput(NULL, selectButtons, FALSE, GAME_BLINK_TICKS);
        switch (key) {
        case KEY_NONE:
            gamePreviewBlink();
            break;
        case KEY_4:
        case KEY_LEFT:
            if (level > 0) {
                level--;
            }
            gamePreview(level);
            break;
        case KEY_6:
        case KEY_RIGHT:
            if (level < lastLevel) {
                level++;
            }
            gamePreview(level);
            break;
        case KEY_ENTER:
            return TRUE;
        case KEY_BREAK:
            return FALSE;
        case KEY_P:
            enterPassword();
            break;
        default:
            gamePreviewKey(key);       // other keys are ignored
            break;
        }
    }
}


// Plays from the selected level on, until the player gives up or all levels are done.
static void play(void) {
    BOOL    goOn;

    while (gamePlay(level) == GAME_DONE) {
        if (level + 1 == levelCount) {
            congratulations();
            return;
        }
        level++;
        goOn = levelDone(level - 1, level > lastLevel);
        if (level > lastLevel) {
            lastLevel = level;
        }
        if (!goOn) {
            return;
        }
    }
}


void main(void) {
    if (lastLevel >= levelCount) {
        lastLevel = levelCount - 1;
    }
    level = lastLevel;
    sdkDetectGamepad();
    sdkStartTicks();
    while (title()) {
        while (selectLevel()) {
            play();
        }
    }
    sdkStopTicks();
    sdkWaitKeyRelease();
    sdkClearScreen();
}
