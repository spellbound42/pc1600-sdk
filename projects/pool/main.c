/*-------------------------------------------------------------------------
;  Solo Pool, a pool game for one player, on the engine engine2d of the SDK
;  (c) spellbound
;
;  The balls are objects that move themselves (OBJECT_SELF_MOVING): the block bouncing moves them and reports what
;  they hit. A ball that hits the cushion at a pocket falls.
;  The game adds the table, the aim, the friction and the rules: all balls down with as few shots as possible.
--------------------------------------------------------------------------*/

#include <string.h>
#include "PC1600.h"
#include "engine2d/engine.h"
#include "engine2d/bouncing.h"
#include "game/sprite.h"

#define PERIOD      4                       // ticks per frame: 16 frames per second
#define STEPS       8                       // per frame at most, for true directions after a hit
#define SIZE        5                       // of a ball
#define RIGHT       118                     // column of the right cushion, the left one is 0
#define MAX_X       (RIGHT - SIZE)          // last place of a ball, the first one is 1
#define MAX_Y       (31 - SIZE)
#define MIDDLE_X    ((1 + MAX_X) / 2)       // place at the pockets in the middle
#define CORNER      4                       // a ball so many dots beside the corner falls
#define MIDDLE      2                       // and so many beside the middle
#define CUE_X       29
#define CUE_Y       13
#define BALLS_MAX   6
#define STRENGTHS   8
#define PANEL       20                      // character column of the panel at the right
#define MOST        99                      // shots that are counted
#define IS_SOUND_OFF    (PEEK8(MODEF) & 0x01)       // BEEP OFF, of BASIC or of the game
#define SHOOT       (CTL_SOUTH | CTL_TR)
#define ABORT       CTL_START               // as BREAK
#define SOUND       CTL_EXTRA1

static const KeyToControl keys[] = {
    {KEYMTX_4, CTL_LEFT},
    {KEYMTX_6, CTL_RIGHT},
    {KEYMTX_8, CTL_UP},
    {KEYMTX_2, CTL_DOWN},
    {KEYMTX_SPACE, CTL_SOUTH},
    {KEYMTX_S, SOUND},
    {0}
};

// In the title picture and after the end of a game: on or back. The title picture takes the first entry too.
static const GamepadToKey titleButtons[] = {
    {CTL_WEST | CTL_NORTH, KEY_ENTER},
    {CTL_SOUTH | CTL_TR, KEY_ENTER},
    {CTL_EAST | CTL_TL | CTL_START, KEY_BREAK},
    {0}
};
#define endButtons  (&titleButtons[1])
static const UCHAR endKeys[] = {KEY_ENTER, KEY_NONE};       // the engine looks for BREAK

static Object balls[BALLS_MAX];             // the first is the cue ball
#define cue         (balls[0])

// --- What there is ---

enum { BALLS };
const Group gameGroups[] = {
    {balls, BALLS_MAX},
    {NULL, 0}
};

static const BYTE cueDots[] = {0x0E, 0x11, 0x11, 0x11, 0x0E};
static const BYTE ballDots[] = {0x0E, 0x1F, 0x1F, 0x1F, 0x0E};
static const BYTE fallingDots[] = {0x00, 0x0E, 0x0E, 0x0E, 0x00};

static void roll(Object *aBall);
static void sink(Object *aBall);

#define BALL_TYPE(aDots) { \
    .dots = aDots, .width = SIZE, .height = SIZE, .strips = 1, \
    .flags = OBJECT_SELF_MOVING, \
    .every = 1, .act = roll \
}
static const ObjectType cueType = BALL_TYPE(cueDots);
static const ObjectType ballType = BALL_TYPE(ballDots);
static const ObjectType fallingType = {
    .dots = fallingDots, .width = SIZE, .height = SIZE, .strips = 1,
    .flags = OBJECT_SELF_MOVING | OBJECT_SAFE,
    .life = 6, .every = 1, .act = sink
};

const Contact gameContacts[] = {            // the block bouncing finds the hits
    {NO_GROUP}
};

// --- State ---

// From title.c, with the title picture in it. The panel stays in it, the table comes anew in each frame.
extern BYTE     screen[LCD_LINES][LCD_LINE_SIZE];
static BYTE     table[2][RIGHT + 1];        // without balls: the first and the last line, the others have only the cushions
static USHORT16 angle;                      // 1024 = a full turn, 0 = right, 256 = down
static UCHAR    strength;                   // 1-8
static UCHAR    held;                       // frames the turn key is down
static UCHAR    dither;                     // see slowDown
static BOOL     moves;                      // the ball is still fast enough
static BOOL     rolling;                    // one of them is
static enum { AIMING, ROLLING, OVER } phase;

static UCHAR    left;                       // balls on the table, without the cue ball
static UCHAR    shots;
static BOOL     cueFell;
static UCHAR    untilMusic;                 // frames, 1 = now, 0 = none to come
#define IS_AFTER_END    (phase == OVER && !untilMusic)      // the game waits for the next one
static BYTE     digits[12][6];              // 0-9, - and blank, as the ROM draws them
#define DIGIT_NONE  10
#define DIGIT_BLANK 11

// The fewest shots, MOST + 1 = none yet. const puts it behind the code, where the start does not clear it: it lasts
// as long as the program is in memory. volatile: the compiler must not take it for the constant.
static const volatile UCHAR best = MOST + 1;
#define SET_BEST(aShots)    (*(volatile UCHAR *)&best = (aShots))

// --- Rolling ---

// Friction in proportion to the speed only, as a constant part per axis would bend the way. The rest of the division
// is not lost: the rounding changes from frame to frame, else slow balls would leave their direction too.
static SHORT16 slowDown(SHORT16 aSpeed) {
    USHORT16 size = aSpeed < 0 ? -aSpeed : aSpeed;

    size -= (size + dither) >> 6;
    if (size >= 48) {                       // 3/16 dot
        moves = TRUE;
    }
    return aSpeed < 0 ? -size : size;
}

static void roll(Object *aBall) {
    if (!(aBall->dx | aBall->dy)) {
        return;
    }
    moves = FALSE;
    aBall->dx = slowDown(aBall->dx);
    aBall->dy = slowDown(aBall->dy);
    if (moves) {
        rolling = TRUE;
    } else {
        aBall->dx = aBall->dy = 0;
    }
}

static void sink(Object *aBall) {           // the shot lasts until the ball is gone
    aBall;
    rolling = TRUE;
}

// --- Sounds --- (rank: a ball that falls is heard before a click)

static const SoundPart click[] = {SOUND_TONE(3, 3500, 2500, 1, 3500), SOUND_END};
static const SoundPart plop[] = {SOUND_TONE(14, 1400, 600, 2, 1000), SOUND_END};
static const SoundPart buzz[] = {SOUND_TONE(15, 400, 400, 6, 300), SOUND_END};

// G C E G, E G, or only the end. Tone and duration of SOUT, the duration in fourths. The program stands still.
static const UCHAR fanfare[][2] = {{143, 16}, {105, 21}, {82, 26}, {68, 31}, {82, 26}, {68, 157}, {0}};
static const UCHAR *music;

static void playMusic(void) {
    if (!IS_SOUND_OFF) {
        for (; *music; music += 2) {
            SOUT(music[0], (USHORT16)music[1] << 2);
        }
    }
    sdkStartControls(keys);                 // the frames go on
    sdkStartFrame();
}

// --- Falling ---

static void countShot(void);

static void fall(Object *aBall) {
    if (aBall != &cue) {
        left--;
        sdkStartEventSound(plop, 1);
    } else {
        cueFell = TRUE;
        if (phase == ROLLING) {             // not after the last ball
            countShot();
            sdkStartEventSound(buzz, 2);
        }
    }
    aBall->dx = aBall->dy = 0;
    sdkChangeObjectType(aBall, &fallingType);
}

static BOOL isFast(SHORT16 aSpeed) {        // half a dot per frame
    return (USHORT16)(aSpeed + 128) >= 256;
}

// A ball at the cushion: is there a pocket? Two balls: a click, unless they only touch gently.
static void hit(Object *aBall, Object *aOther) {
    UCHAR   x = DOT_X(aBall), y = DOT_Y(aBall);

    if (aOther) {
        if (isFast(aBall->dx) || isFast(aBall->dy) || isFast(aOther->dx) || isFast(aOther->dy)) {
            sdkStartEventSound(click, 0);
        }
        return;
    }
    if (((UCHAR)(x - 2 - CORNER) >= MAX_X - 2 - 2 * CORNER && (UCHAR)(y - 2 - CORNER) >= MAX_Y - 2 - 2 * CORNER)
            || (UCHAR)(x - (MIDDLE_X - MIDDLE)) <= 2 * MIDDLE) {
        fall(aBall);
    }
}

static const Bouncing cushions = {
    .left = 1, .top = 1, .right = RIGHT - 1, .bottom = 30, .loss = 3, .steps = STEPS, .hit = hit
};

// --- Picture ---

static void drawTable(void) {               // once
    static const BYTE hole[] = {0x3F, 0x3F, 0x3F, 0x1F, 0x0F, 0x07};    // a quarter of it, in the corner at the top
    static const BYTE lowHole[] = {0xFC, 0xFC, 0xFC, 0xF8, 0xF0, 0xE0};
    UCHAR   n;

    memset(table[0], 0x01, sizeof table[0]);
    memset(table[1], 0x80, sizeof table[1]);
    table[0][0] = table[0][RIGHT] = table[1][0] = table[1][RIGHT] = 0xFF;
    for (n = 0; n < sizeof hole; n++) {
        table[0][n] |= hole[n];
        table[0][RIGHT - n] |= hole[n];
        table[1][n] |= lowHole[n];
        table[1][RIGHT - n] |= lowHole[n];
    }
    memset(&table[0][MIDDLE_X + 2 - 3], 0x07, 7);
    memset(&table[1][MIDDLE_X + 2 - 3], 0xE0, 7);
}

// Upright, as more is up: two blocks per line, the first one at the bottom. Of those not reached only the lowest dots.
static void drawStrength(void) {
    BYTE    *line = &screen[LCD_LINES][PANEL * 6 + 29];
    UCHAR   n;

    for (n = 0; n < STRENGTHS; n += 2) {
        line -= LCD_LINE_SIZE;
        memset(line, strength > n + 1 ? 0xEE : strength > n ? 0xE8 : 0x88, 6);
    }
}

static void drawDigit(BYTE *aDest, UCHAR aDigit) {
    memcpy(aDest, digits[aDigit], sizeof digits[0]);
}

// Where the numbers are: in the game below their text, beside the strength. At the end behind it, there is more to tell.
#define BELOW(aLine)    (&screen[(aLine) + 1][(PANEL + 2) * 6])
#define BEHIND(aLine)   (&screen[aLine][(PANEL + 4) * 6])

// A number of two digits, or -
static void drawNumber(BYTE *aDest, UCHAR aValue) {
    UCHAR   tens = DIGIT_BLANK;

    if (aValue > MOST) {
        aValue = DIGIT_NONE;
    } else if (aValue > 9) {
        tens = 0;
        do {
            aValue -= 10;
            tens++;
        } while (aValue > 9);
    }
    drawDigit(aDest, tens);
    drawDigit(aDest + sizeof digits[0], aValue);
}

static void countShot(void) {
    if (shots < MOST) {
        shots++;
    }
    drawNumber(BELOW(0), shots);
}

// Text of the ROM on the LCD, and the line into the buffer
static void print(UCHAR aColumn, UCHAR aLine, const CHAR *aText) {
    CRSRSET(aColumn, aLine);
    PRTASTR(STR_TERM, (const BYTE *)aText);
    SAVELCD(aLine, screen[aLine]);
}

// The digits, so that no text is written while balls roll.
static void preparePanel(void) {
    memset(screen, 0, sizeof screen);
    sdkClearScreen();
    print(0, 2, "0123456789- ");
    memcpy(digits, screen[2], sizeof digits);
}

// --- Aim ---

// 255 * sin of a quarter turn in 64 steps
static const UCHAR sines[65] = {
    0, 6, 13, 19, 25, 31, 37, 44, 50, 56, 62, 68, 74, 80, 86, 92, 98, 103, 109, 115, 120, 126,
    131, 136, 142, 147, 152, 157, 162, 167, 171, 176, 180, 185, 189, 193, 197, 201, 205, 208, 212, 215, 219, 222,
    225, 228, 231, 233, 236, 238, 240, 242, 244, 246, 247, 249, 250, 251, 252, 253, 254, 254, 255, 255, 255
};

static SHORT16 readSine(USHORT16 aAngle) {
    USHORT16 n = aAngle & 511;
    UCHAR   rest;
    SHORT16 sine;

    if (n > 256) {
        n = 512 - n;
    }
    rest = n & 3;
    n >>= 2;
    sine = sines[n];
    if (rest) {
        sine += ((sines[n + 1] - sine) * rest + 2) >> 2;
    }
    return aAngle & 512 ? -sine : sine;
}

// The line from the cue ball to the cushion
static void drawAim(void) {
    SHORT16 dx = readSine(angle + 256) << 2;    // 4 dots
    SHORT16 dy = readSine(angle) << 2;
    USHORT16 x = cue.x + DOTS(2) + 128;
    USHORT16 y = cue.y + DOTS(2) + 128;
    UCHAR   column, row;

    for (;;) {
        x += dx;
        y += dy;
        column = x >> 8;
        row = y >> 8;
        if ((UCHAR)(column - 1) >= RIGHT - 1 || (UCHAR)(row - 1) >= 30) {
            return;
        }
        screen[row >> 3][column] |= 1 << (row & 7);
    }
}

void gameDraw(void) {
    memcpy(screen[0], table[0], RIGHT + 1);
    memset(screen[1], 0, RIGHT + 1);
    memset(screen[2], 0, RIGHT + 1);
    memcpy(screen[3], table[1], RIGHT + 1);
    screen[1][0] = screen[1][RIGHT] = screen[2][0] = screen[2][RIGHT] = 0xFF;
    if (phase == AIMING) {
        drawAim();
        drawStrength();
    }
    sdkDrawObjects(&screen[0][0]);
    sdkLoadLcd(&screen[0][0], LCD_ALL_LINES);
}

static void aim(void) {
    SHORT16 turn;

    if (sdkControlsHeld & (CTL_LEFT | CTL_RIGHT)) {     // a tap is a fine step, held it goes faster
        turn = held < 5 ? 1 : held < 10 ? 4 : 16;
        if (held < 10) {
            held++;
        }
        angle += sdkControlsHeld & CTL_LEFT ? -turn : turn;
    } else {
        held = 0;
    }
    if (sdkControlsDown & CTL_UP && strength < STRENGTHS) {
        strength++;
    }
    if (sdkControlsDown & CTL_DOWN && strength > 1) {
        strength--;
    }
    if (sdkControlsDown & SHOOT) {
        cue.dx = readSine(angle + 256) * strength;      // up to 8 dots per frame
        cue.dy = readSine(angle) * strength;
        countShot();
        phase = ROLLING;                    // from the next frame on
    }
}

// --- Rules ---

static BOOL isFree(UCHAR aX) {              // for the cue ball
    const Object *each;

    for (each = &balls[1]; each < &balls[BALLS_MAX]; each++) {
        if (each->type && (UCHAR)(DOT_X(each) - aX + SIZE) <= 2 * SIZE
                && (UCHAR)(DOT_Y(each) - CUE_Y + SIZE) <= 2 * SIZE) {
            return FALSE;
        }
    }
    return TRUE;
}

static void placeCue(void) {                // on its spot, or to the right of it
    UCHAR   x = CUE_X;

    while (!isFree(x)) {
        x++;
    }
    cue.type = NULL;                        // so it gets the first place again
    sdkAddObject(BALLS, &cueType, (SHORT16)((USHORT16)x << 8), DOTS(CUE_Y));
}

static void setTable(void) {
    static const UCHAR places[BALLS_MAX - 1][2] = {{78, 13}, {84, 9}, {84, 17}, {90, 5}, {90, 21}};
    const UCHAR *place = places[0];
    UCHAR   n;

    sdkResetEngine2D();
    placeCue();
    for (n = BALLS_MAX - 1; n; n--, place += 2) {
        sdkAddObject(BALLS, &ballType, (SHORT16)((USHORT16)place[0] << 8), (SHORT16)((USHORT16)place[1] << 8));
    }
    left = BALLS_MAX - 1;
    cueFell = FALSE;
    shots = 0;
    untilMusic = 0;
    angle = 0;
    strength = 4;
    phase = AIMING;
    memset(&screen[1][PANEL * 6], 0, 6 * 6);
    memset(&screen[3][PANEL * 6], 0, 6 * 6);
    print(PANEL, 0, "Shot  ");
    print(PANEL, 2, "Best  ");
    drawNumber(BELOW(0), 0);
    drawNumber(BELOW(2), best);
}

static void endGame(void) {
    phase = OVER;
    untilMusic = 9;                         // the ball falls first
    memcpy(&screen[1][PANEL * 6], &screen[2][PANEL * 6], 4 * 6);    // Best
    memset(&screen[3][PANEL * 6], 0, 6 * 6);
    music = fanfare[4];
    if (shots < best) {
        music = fanfare[0];
        SET_BEST(shots);
        print(PANEL, 2, "Record");
    } else {
        print(PANEL, 2, "Done  ");
    }
    drawNumber(BEHIND(0), shots);
    drawNumber(BEHIND(1), best);
}

BOOL gameUpdate(void) {
    UCHAR   key;

    dither = (dither + 13) & 63;
    if (IS_AFTER_END) {
        key = sdkWaitInput(endKeys, endButtons, FALSE, 0);
        if (key == KEY_ENTER) {
            phase = AIMING;                 // a new table, else it is the end of the program
        }
        if (key != KEY_NONE) {
            return FALSE;
        }
    } else if (sdkControlsDown & ABORT) {
        return FALSE;
    }
    if (sdkControlsDown & SOUND) {
        BONOFF(!IS_SOUND_OFF);
        sdkStartEventSound(plop, 1);        // heard if it is on now
    }
    if (untilMusic > 1) {
        untilMusic--;
    }
    if (untilMusic == 1) {
        cue.dx = cue.dy = 0;                // it does not roll on after the music
        playMusic();
        if (BREAKCHK()) {                   // still a BREAK in the game
            return FALSE;
        }
        untilMusic = 0;
        print(PANEL, 3, "ENTER ");
        sdkWaitInput(endKeys, endButtons, TRUE, 0);     // what is held from the game does not go on
    } else if (phase == AIMING) {
        aim();
    } else if (rolling) {                   // also after the last ball, until the music begins
        sdkMoveBouncing(BALLS, &cushions);
        if (!left && phase == ROLLING) {
            endGame();
        }
    } else if (phase == ROLLING) {
        if (cueFell) {
            placeCue();
            cueFell = FALSE;
        }
        phase = AIMING;
    }
    rolling = FALSE;
    return TRUE;
}

// After BLOAD until any key or button. FALSE: BREAK, or a button for it.
static BOOL showTitle(void) {
    if (!screen[0][0]) {                    // no cushion there yet: the title picture is still complete
        sdkLoadLcd(&screen[0][0], LCD_ALL_LINES);
        return sdkWaitInput(NULL, titleButtons, TRUE, WAIT_NO_LIMIT) != KEY_BREAK;
    }
    return TRUE;
}

void main(void) {
    BOOL    soundOff = IS_SOUND_OFF;        // BEEP OFF set in BASIC

    sdkStartTicks();
    sdkDetectGamepad();
    sdkWaitKeyRelease();
    if (showTitle()) {
        preparePanel();
        drawTable();
        do {                                // BREAK on a new table and after the end of a game leaves, else a new table
            setTable();
            sdkStartControls(keys);         // the key that ended the title does not shoot
            sdkRunEngine2D(PERIOD);
            sdkWaitKeyRelease();
        } while (shots && !IS_AFTER_END);
    }
    sdkWaitKeyRelease();
    BONOFF(soundOff);
    sdkStopTicks();
    sdkClearScreen();
}
