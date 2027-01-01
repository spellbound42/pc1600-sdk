/*-------------------------------------------------------------------------
;  MOON ROVER: a side scroller for the SHARP PC-1600
;  (c) spellbound
;
;  Needs a RAM module of 16 KB or more in slot 1.
;
;  A rover drives from station to station over a moon with craters and rocks,
;  jumps and shoots. Drifters above it drop bombs. See design.md.
;
;  8      jump                      4 / 6  brake / accelerate
;  SPACE  shoot forward and up, also held
;  P      pause                     S      sound off / on
;  BREAK  back to the choice of the level, there: end
;  Gamepad on a MEP r4: left / right brake / accelerate, TL, East or up jump, TR or South
;  shoot, Start BREAK. In the menus TR and South go on, TL, East and Start go back.
;  There cursor left / right choose among the checkpoints reached.
--------------------------------------------------------------------------*/

#include <string.h>
#include "PC1600.h"
#include "effects.h"
#include "levels.h"
#include "station.h"

#define LINES_BELOW     0x0E        // LCD lines 1-3 for sdkLoadLcd, line 0 is the sky

#define STEP            4           // dots the ground moves per frame
#define PERIOD          6           // ticks (1/64 s) per frame: 10 frames per second

#define ROVER_W         15
#define ROVER_START     52          // screen column of the rover
#define ROVER_MIN       30
#define ROVER_MAX       88
#define ROVER_TOP       18          // top screen row of the rover on the ground

// Movement of the rover on the screen, in 1/8 dots per frame
#define PART            8
#define SPEED_BRAKE     16
#define SPEED_AHEAD     12
#define ACCELERATION    2           // per frame, braking works at once
#define SLOWING         4           // per frame without a key, on the ground only
#define JET_POWER       2           // per frame, in the air
#define WHEEL_REAR      3           // rover column of the wheel centres
#define WHEEL_MIDDLE    7
#define WHEEL_FRONT     12

#define JUMP_FRAMES     16          // duration of a jump
#define JUMP_EARLY      2           // a key this many frames before the landing starts the next jump

#define ROCK_BITE       8           // columns a shot takes off a rock
#define ROCK_UPPER      0xE0        // a rock is 5 dots high: 3 in LCD line 2, 2 in LCD line 3
#define ROCK_CORNER     0xC0        // its first and last column
#define ROCK_LOWER      0x03
#define CORE_W          16          // the hard core at the rear end of a rock, shots do not wear it
#define CORE_MARK       0x10        // it is a dot higher, so this dot tells it from the rest
#define OBSTACLE_MAX    60          // the widest crater or rock of the levels, needs the jets

#define GROUND_LINE     0x04        // surface, b0 and b1 belong to the space above
#define GROUND_SOLID    0xFC

// The actions of the game as controls of util/controls. The stick and one button are enough to drive: up jumps,
// South shoots.
#define PAD_BACK        CTL_LEFT
#define PAD_AHEAD       CTL_RIGHT
#define PAD_JUMP        (CTL_UP | CTL_TL | CTL_EAST)
#define PAD_FIRE        (CTL_SOUTH | CTL_TR)
#define PAD_LEAVE       CTL_START   // gamepad only, BREAK comes from its latch
#define PAD_PAUSE       CTL_EXTRA1  // keys only
#define PAD_SOUND       CTL_EXTRA2

// Which event is heard, if several come together: the highest
#define RANK_SHOT       1
#define RANK_JUMP       2
#define RANK_DRIFTER    3

#define OFF             0xFF        // y of a shot or a bomb that is not there
#define RELOAD_FRAMES   4           // between two shots

#define DASH_W          12          // the shot forward: 12 x 1 dots
#define DASH_SPEED      6
#define DASH_END        144         // its last column
#define BEAM_W          2           // the shot up: 2 x 5 dots
#define BEAM_H          5
#define BEAM_SPEED      4
#define BEAM_ROOF       7           // rover column it starts from

#define DRIFTERS        3           // at the same time, the level can allow less
#define BOMBS           6           // at the same time, two per drifter
#define DRIFTER_W       13
#define DRIFTER_H       6
#define DRIFTER_SPEED   2           // dots per frame
#define HUNTER_SPEED    4
#define DRIFTER_GONE    243         // column of a drifter that left the screen on the left, wraps
#define JET_W           4
#define BURST_FRAMES    5
#define BOMB_W          4
#define BOMB_H          4
#define BOMB_TOP        6           // screen row where a bomb starts
#define BOMB_GROUND     22          // and where it lands
#define BOMB_DRIFT      1           // dots per frame towards the place of the rover
#define BOMB_LEAD       16          // columns a bomb drifts while it falls, a row per frame
#define BOMB_LEAD_REAR  20          // the same for its front end, out of the line of the shots
#define BOMB_GRAZE      4           // columns a bomb may overlap the rover without a crash
#define BOMB_ROOM       8           // the rover needs this room to brake for a bomb

#define MINE_LEAD       68          // the miner drops its mine this far ahead of the rover
#define MINE_W          16          // the crater it blows
#define MINE_ROOM       48          // free ground it needs on both sides

#define CRAB_BOMBS      2
#define CRAB_SPACING    10          // columns between its bombs: both fall before it is above the rover


#define STATION_START   (ROVER_START - 28)      // column of the station, the rover is inside
#define STATION_INSIDE  20          // the rover is inside, when it is this far behind the left end
#define STATION_AWAY    (LCD_LINE_SIZE + 32)    // where it comes from: a jump ends before it is there
#define STATION_NONE    1000

#define ROVERS          3           // at the start of a game, and at least at a checkpoint
#define ROVERS_MAX      5           // from the second stage on a level without a crash gives one more
#define STAGE           4           // levels from one checkpoint to the next, a power of 2
#define SCORE_DRIFTER   100
#define SCORE_JUMPED    50          // a crater or a rock
#define SCORE_ROCK      20          // a rock shot away
#define SCORE_CLEAN     500         // a level without a crash
#define SCORE_ROVER     1000        // a rover left after the last level
#define SCORE_MAX       65000U      // U: else long, and much more code
#define SCORE_DIGITS    5
#define SCORE_X         135         // the score at the right end of LCD line 0
#define SCORE_W         (LCD_LINE_SIZE - SCORE_X)
#define DIGIT_W         4
#define SPARE_W         8
#define SPARES_W        ((ROVERS_MAX - 1) * SPARE_W)


// The keys of the drive
static const KeyToControl keys[] = {
    {KEYMTX_S, PAD_SOUND},
    {KEYMTX_4, CTL_LEFT},
    {KEYMTX_P, PAD_PAUSE},
    {KEYMTX_SPACE, CTL_TR},
    {KEYMTX_6, CTL_RIGHT},
    {KEYMTX_8, CTL_UP},
    {0}
};

// The buttons of the gamepad where the game waits for any key, and in the choice of the level. A page after a drive takes
// the end of the second table.
static const GamepadToKey anyButton[] = {
    {CTL_EAST | CTL_TL | CTL_START, KEY_BREAK},
    {CTL_SOUTH | CTL_TR | CTL_WEST | CTL_NORTH, KEY_ENTER},
    {0}
};
static const GamepadToKey choiceButtons[] = {
    {CTL_RIGHT, KEY_RIGHT},
    {CTL_LEFT, KEY_LEFT},
    {CTL_EAST | CTL_TL | CTL_START, KEY_BREAK},
    {CTL_SOUTH | CTL_TR, KEY_ENTER},
    {0}
};
#define pageButtons     (&choiceButtons[2])
static const UCHAR pageKeys[] = {KEY_ENTER, KEY_BREAK, KEY_NONE};
#define noKeys          (&pageKeys[2])

// How a drive ended
#define DRIVE_BREAK     0
#define DRIVE_ARRIVED   1
#define DRIVE_LOST      2

// One byte per dot column, b0 = top. Two phases of the wheels.
static const BYTE rover[2][ROVER_W] = {
    {0x00, 0x58, 0xBF, 0xB8, 0x58, 0x1C, 0x5A, 0xBA, 0xBA, 0x5E, 0x1C, 0x58, 0xB8, 0xB0, 0x50},
    {0x00, 0x58, 0xFF, 0xF8, 0x58, 0x1C, 0x5A, 0xFA, 0xFA, 0x5E, 0x1C, 0x58, 0xF8, 0xF0, 0x50},
};

// Height of the rover in each frame of a jump.
static const UCHAR jump[JUMP_FRAMES] = {0, 2, 4, 6, 8, 9, 9, 10, 10, 10, 9, 9, 8, 6, 4, 2};

// Its pattern repeats with the dots the ground moves per frame, so it does not smear.
static const BYTE coreUpper[STEP] = {0xF0, 0xF0, 0x30, 0x30};

static const BYTE saucer[DRIFTER_W] = {
    0x08, 0x14, 0x1C, 0x16, 0x1D, 0x15, 0x1D, 0x15, 0x1D, 0x16, 0x1C, 0x14, 0x08,
};
static const BYTE crab[DRIFTER_W] = {
    0x38, 0x08, 0x1D, 0x16, 0x3C, 0x14, 0x1C, 0x14, 0x3C, 0x16, 0x1D, 0x08, 0x38,
};

static const BYTE hunter[DRIFTER_W] = {
    0x04, 0x04, 0x0C, 0x0C, 0x1E, 0x1E, 0x1E, 0x1E, 0x3F, 0x3F, 0x25, 0x25, 0x25,
};
static const BYTE miner[DRIFTER_W] = {
    0x08, 0x0C, 0x1E, 0x1B, 0x3F, 0x3F, 0x1B, 0x3F, 0x3F, 0x1B, 0x1E, 0x0C, 0x08,
};

// The look of a drifter tells what it does.
static const BYTE *const drifterSprites[] = {saucer, crab, hunter, miner};      // by DRIFTER_...

static const BYTE burst[DRIFTER_W] = {
    0x00, 0x21, 0x12, 0x00, 0x2D, 0x1E, 0x33, 0x1E, 0x2D, 0x00, 0x12, 0x21, 0x00,
};
static const BYTE jetFront[JET_W] = {0x07, 0x07, 0x02, 0x02};
static const BYTE jetRear[JET_W] = {0x02, 0x02, 0x07, 0x07};
static const BYTE bomb[BOMB_W] = {0x06, 0x0F, 0x0F, 0x06};
static const BYTE mine[BOMB_W] = {0x09, 0x06, 0x06, 0x09};
static const BYTE dash[DASH_W] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
static const BYTE beam[BEAM_W] = {0x1F, 0x1F};

static const BYTE digits[10][3] = {
    {0x3E, 0x22, 0x3E}, {0x24, 0x3E, 0x20}, {0x3A, 0x2A, 0x2E}, {0x2A, 0x2A, 0x3E}, {0x0E, 0x08, 0x3E},
    {0x2E, 0x2A, 0x3A}, {0x3E, 0x2A, 0x3A}, {0x02, 0x02, 0x3E}, {0x3E, 0x2A, 0x3E}, {0x2E, 0x2A, 0x3E},
};
static const BYTE spareRover[SPARE_W] = {0x0C, 0x1C, 0x0E, 0x1E, 0x0C, 0x1C, 0x08, 0x00};

// Comes with the title picture in it, which the first drive draws over.
extern BYTE     screen[LCD_LINES][LCD_LINE_SIZE];
static BYTE     spareDots[SPARES_W];        // LCD line 0: its left end, the spare rovers
static BYTE     scoreDots[SCORE_W];         // and its right end, the score

// The course as rings of columns. left is the column at the left edge of the screen, head the next one to
// build, both wrap as UCHAR. The hills move more slowly, on their own.
static ScrollRing   upper;          // LCD line 2: rocks
static ScrollRing   lower;          // LCD line 3: rocks and ground
static ScrollRing   hills;          // LCD line 1: background
static UCHAR    left;
static UCHAR    head;

static UCHAR    level;              // 0-based
// The highest checkpoint reached, as the level that starts there. const puts it behind the code, where
// the start does not clear it: it lasts as long as the program is in memory. volatile: the compiler
// must not take it for 0.
static const volatile UCHAR reached = 0;
#define SET_REACHED(aLevel)     (*(volatile UCHAR *)&reached = (aLevel))
static const Event *nextEvent;      // what comes after the gap
static SHORT16  stationX;           // column of the station, STATION_NONE
static BOOL     arriving;           // the way ends at the station ahead
static UCHAR    rovers;             // left, with the one that drives
static UCHAR    roversLeft;         // at the end of the level, before new ones come
static BOOL     godMode;           // for tests: a crash costs no rover
static USHORT16 score;
static UCHAR    scoreDigits[SCORE_DIGITS];
static UCHAR    passed;             // ring column behind the rover up to which the way is counted
static BOOL     passing;            // an obstacle began there

static USHORT16 seed;
static USHORT16 gap;                // columns of free ground left
static UCHAR    crater;             // columns of the crater left
static UCHAR    rock;               // columns of the rock left
static UCHAR    rockWidth;          // width of the last rock
static BOOL     rockHard;           // the last rock has a core

static BOOL     solid;

static UCHAR    roverX;             // screen column
static USHORT16 roverPos;           // the same in 1/8 dots
static SHORT8   roverSpeed;         // 1/8 dots per frame, below 0 = back
static BOOL     skyUsed;            // LCD line 0 has to be written once more
static BYTE     jets;               // PAD_BACK or PAD_AHEAD while that jet burns, else 0
static BOOL     jumping;
static UCHAR    jumpPos;
static UCHAR    hits;

static BOOL     soundOff;

static UCHAR    reload;             // frames until the next shot
static UCHAR    dashX, dashY;
static UCHAR    beamX, beamY;

typedef struct {
    BOOL    active;
    UCHAR   kind;                   // DRIFTER_...
    UCHAR   x;
    UCHAR   bombs;                  // it still has
    UCHAR   dropX;                  // crab: column of its second bomb
    UCHAR   burst;                  // frames left of its explosion
} Drifter;

#define BOMB_BEHIND     0           // it drifts to the right
#define BOMB_AHEAD      1           // it drifts to the left
#define BOMB_MINE       2           // the same, and it blows a crater

typedef struct {
    UCHAR   x, y;                   // x wraps: 253 is 3 columns left of the screen. y OFF: no bomb
    UCHAR   kind;                   // BOMB_...
} Bomb;

static Drifter  drifters[DRIFTERS];
static Bomb     bombs[BOMBS];

// Without sound the effects are silent and take the same time.
static void setSoundOff(BOOL aOff) {
    soundOff = aOff;
    BONOFF(aOff);
}


static UCHAR randomByte(void) {
    seed ^= seed << 7;
    seed ^= seed >> 9;
    seed ^= seed << 8;
    return (UCHAR)(seed >> 8);
}


// The score as digits, the highest first.
static void splitScore(void) {
    static const USHORT16 powers[SCORE_DIGITS] = {10000, 1000, 100, 10, 1};
    USHORT16    rest = score;
    UCHAR       n, digit;

    for (n = 0; n < SCORE_DIGITS; n++) {
        for (digit = 0; rest >= powers[n]; digit++) {
            rest -= powers[n];
        }
        scoreDigits[n] = digit;
    }
}


// LCD line 0: the spare rovers on the left, the score on the right.
static void drawSkyLine(void) {
    BYTE    *dst = spareDots;
    UCHAR   n;

    memset(spareDots, 0, SPARES_W);
    for (n = 1; n < rovers; n++, dst += SPARE_W) {
        memcpy(dst, spareRover, SPARE_W);
    }
    splitScore();
    dst = &scoreDots[1];
    for (n = 0; n < SCORE_DIGITS; n++, dst += DIGIT_W) {
        memcpy(dst, digits[scoreDigits[n]], DIGIT_W - 1);
    }
    skyUsed = TRUE;
}


static void addScore(USHORT16 aPoints) {
    score = aPoints < SCORE_MAX - score ? score + aPoints : SCORE_MAX;
    drawSkyLine();
}


// A drifter comes, if there is room for one more: a crab from the left, the others from the right.
static void launchDrifter(UCHAR aKind) {
    Drifter *drifter = drifters;
    UCHAR   n;

    for (n = levels[level].drifters; n; n--, drifter++) {
        if (!drifter->active) {
            drifter->active = TRUE;
            drifter->kind = aKind;
            if (aKind == DRIFTER_CRAB) {
                drifter->x = DRIFTER_GONE;
                drifter->bombs = CRAB_BOMBS;
            } else {
                drifter->x = LCD_LINE_SIZE;
                drifter->bombs = 1;
            }
            drifter->burst = 0;
            return;
        }
    }
}


// The gap in front of the next event of the level ends here.
static void startEvent(void) {
    UCHAR   value;

    if (arriving) {
        return;
    }
    do {
        value = nextEvent->what & EVENT_VALUE;
        switch (nextEvent->what & EVENT_KIND) {
        case EVENT_STATION:
            arriving = TRUE;
            stationX = STATION_AWAY;
            return;
        case EVENT_CRATER:
            crater = value;
            break;
        case EVENT_ROCK:
            rock = rockWidth = value & (UCHAR)~EVENT_HARD;
            rockHard = value & EVENT_HARD;
            break;
        default:
            launchDrifter(value);
            break;
        }
        nextEvent++;
        gap = nextEvent->gap << 2;
    } while (!gap);
}


// Builds the next column of the course.
static void buildColumn(void) {
    UCHAR   r = randomByte();
    BYTE    up = 0;
    BYTE    low;

    if (solid) {
        low = GROUND_SOLID;
        if ((r & 7) == 0) {
            low &= ~(BYTE)0x20;             // light dots make the movement visible
        } else if ((r & 7) == 1) {
            low &= ~(BYTE)0x80;
        }
    } else {
        low = GROUND_LINE;
        if ((r & 7) == 0) {
            low |= 0x10;
        } else if ((r & 7) == 1) {
            low |= 0x40;
        }
    }

    if (crater) {
        crater--;
        low = crater ? 0x80 : GROUND_SOLID; // the bottom, at last the other edge
    } else if (rock) {
        low |= ROCK_LOWER;
        if (rockHard && rock <= CORE_W) {
            up = (rock == 1) ? coreUpper[0] : coreUpper[rock & (STEP - 1)];
        } else {
            up = (rock == rockWidth || rock == 1) ? ROCK_CORNER : ROCK_UPPER;
        }
        rock--;
    } else if (gap) {
        gap--;
        if (gap == 0) {
            startEvent();
            if (crater) {
                low = GROUND_SOLID;         // the edge
            }
        }
    }
    upper.columns[head] = up;
    lower.columns[head] = low;
    head++;
}


// A chain of hills, one dot high, closed at the ring end.
static void buildHills(void) {
    UCHAR   n = 0;
    BYTE    dot = 0x40;                     // 0x40 low to 0x02 high
    BOOL    rising = TRUE;

    do {
        hills.columns[n] = dot;
        if ((n & 3) == 3) {
            if (rising) {
                dot >>= 1;
                if (dot == 0x02 || (dot < 0x10 && (randomByte() & 3) == 0)) {
                    rising = FALSE;
                }
            } else {
                dot <<= 1;
                if (dot == 0x40) {
                    rising = TRUE;
                }
            }
            if (n >= 232 && dot != 0x40) {
                rising = FALSE;             // down again before the ring closes
            }
        }
        n++;
    } while (n);
}


// Draws the rover over the scene. TRUE: it touches a rock.
static BOOL drawRover(UCHAR aHeight) {
    const BYTE  *picture = rover[(left >> 2) & 1];
    UCHAR       top = ROVER_TOP - aHeight;

    sdkDrawSprite(&screen[0][0], picture, ROVER_W, roverX, top);
    return sdkIsSpriteHittingRing(&upper, picture, ROVER_W, roverX, top)
        || sdkIsSpriteHittingRing(&lower, picture, ROVER_W, roverX, top);
}


// Draws a sprite of up to 8 rows at column aX, screen row aY. aX wraps: 253 is 3 columns left of the screen.
static void drawSprite(UCHAR aX, UCHAR aY, const BYTE *aSprite, UCHAR aWidth) {
    sdkDrawSprite(&screen[0][0], aSprite, aWidth, aX > LCD_LINE_SIZE ? (SHORT16)aX - 256 : aX, aY);
}


static BOOL overCrater(UCHAR aWheel) {
    return (lower.columns[SCROLL_RING_INDEX(lower, roverX + aWheel)] & GROUND_LINE) == 0;
}


// The station in front of everything else: what is inside is hidden.
static void drawStation(void) {
    const BYTE  *src = &station[0][0];
    SHORT16     x = stationX;
    UCHAR       n, column;
    BYTE        top;

    for (n = STATION_W; n; n--, x++) {
        if (x < 0 || x >= LCD_LINE_SIZE) {
            src += 3;
            continue;
        }
        column = (UCHAR)x;
        top = *src++;
        if (top) {                          // covers from its highest dot on
            screen[1][column] = (screen[1][column] & ~(top | (BYTE)-top)) | top;
        }
        screen[2][column] = *src++;
        screen[3][column] = (screen[3][column] & ~0x03) | *src++;
    }
}


// Draws the frame and writes it to the LCD. TRUE: the rover crashed.
static BOOL drawFrame(void) {
    UCHAR   height = jumping ? jump[jumpPos] : 0;
    BYTE    lines = LINES_BELOW;
    BOOL    crash;
    BOOL    sky = beamY < 8;
    UCHAR   n;

    for (n = 0; n < DRIFTERS; n++) {
        if (drifters[n].active) {
            sky = TRUE;
        }
    }
    for (n = 0; n < BOMBS; n++) {
        if (bombs[n].y < 8) {
            sky = TRUE;
        }
    }
    if (sky || skyUsed) {
        lines = LCD_ALL_LINES;
        memset(screen[0], 0, LCD_LINE_SIZE);
        memcpy(screen[0], spareDots, SPARES_W);
        memcpy(&screen[0][SCORE_X], scoreDots, SCORE_W);
        for (n = 0; n < DRIFTERS; n++) {    // the spare rovers make room for a drifter
            if (drifters[n].active && (drifters[n].x < SPARES_W || drifters[n].x > LCD_LINE_SIZE)) {
                memset(screen[0], 0, SPARES_W);
            }
        }
    }
    skyUsed = sky;
    upper.first = lower.first = left;
    sdkDrawScrollRing(&screen[0][0], &hills);
    sdkDrawScrollRing(&screen[0][0], &upper);
    sdkDrawScrollRing(&screen[0][0], &lower);
    for (n = 0; n < DRIFTERS; n++) {
        if (drifters[n].active) {
            drawSprite(drifters[n].x, 0, drifters[n].burst ? burst : drifterSprites[drifters[n].kind], DRIFTER_W);
        }
    }
    for (n = 0; n < BOMBS; n++) {
        if (bombs[n].y != OFF) {
            drawSprite(bombs[n].x, bombs[n].y, bombs[n].kind == BOMB_MINE ? mine : bomb, BOMB_W);
        }
    }
    if (sky) {                              // drifters pass behind the score
        memcpy(&screen[0][SCORE_X], scoreDots, SCORE_W);
    }
    if (dashY != OFF) {
        drawSprite(dashX, dashY, dash, DASH_W);
    }
    if (beamY != OFF) {
        drawSprite(beamX, beamY, beam, BEAM_W);
    }
    if (jets & PAD_BACK) {
        drawSprite(roverX + ROVER_W, ROVER_TOP + 3 - height, jetFront, JET_W);
    } else if (jets & PAD_AHEAD) {
        drawSprite(roverX - JET_W, ROVER_TOP + 3 - height, jetRear, JET_W);
    }
    crash = drawRover(height);
    if (!jumping && (overCrater(WHEEL_REAR) || overCrater(WHEEL_MIDDLE) || overCrater(WHEEL_FRONT))) {
        crash = TRUE;
    }
    if (stationX != STATION_NONE) {
        drawStation();
    }
    sdkLoadLcd(&screen[0][0], lines);
    return crash;
}


#define TEXT_SIZE   (LCD_LINE_SIZE / 6 + 8)     // a line and the longest number behind it

static CHAR *putText(CHAR *aDest, const CHAR *aText) {
    while (*aText) {
        *aDest++ = *aText++;
    }
    return aDest;
}


// Writes aNumber with 2 digits.
static CHAR *putNumber(CHAR *aDest, UCHAR aNumber) {
    *aDest = '0';
    while (aNumber >= 10) {                 // a division takes much more code
        aNumber -= 10;
        ++*aDest;
    }
    *++aDest = '0' + aNumber;
    return ++aDest;
}


// Nothing in the air any more.
static void clearAir(void) {
    UCHAR   n;

    for (n = 0; n < DRIFTERS; n++) {
        drifters[n].active = FALSE;
    }
    for (n = 0; n < BOMBS; n++) {
        bombs[n].y = OFF;
    }
    dashY = beamY = OFF;
    skyUsed = TRUE;
}


static void roverStart(void) {
    roverX = ROVER_START;
    roverPos = ROVER_START * PART;
    roverSpeed = 0;
    jets = 0;
    passed = left + ROVER_START;
    passing = FALSE;
}


// The crash: a tone, then the ground is filled up to some way ahead of the place where the rover
// starts again. An obstacle that begins there goes as a whole.
static void crashed(void) {
    UCHAR   column = left;
    UCHAR   n;

    if (hits < 99) {
        hits++;
    }
    if (!godMode) {
        rovers--;
    }
    sdkStopSounds();
    sdkPlaySound(effectCrash);
    SWAIT(TICKS_PER_SECOND / 8);
    n = (roverX > ROVER_START ? roverX : ROVER_START) + ROVER_W + OBSTACLE_MAX;
    while (column != head && (n || upper.columns[column] || lower.columns[column] == GROUND_SOLID || !(lower.columns[column] & GROUND_LINE))) {
        if (solid && !n && !upper.columns[column] && (lower.columns[column] & GROUND_LINE)) {
            break;                          // filled ground looks like the edge of a crater
        }
        upper.columns[column] = 0;
        lower.columns[column] = solid ? GROUND_SOLID : GROUND_LINE;
        column++;
        if (n) {
            n--;
        }
    }
    if (column == head) {                   // also the part that is not built yet
        crater = rock = 0;
    }
    jumping = FALSE;
    clearAir();
    roverStart();
    drawSkyLine();
}


static void startDrive(void) {
    UCHAR   n;

    seed = 0x1600;
    left = head = 0;
    hills.first = 0;
    crater = rock = 0;
    arriving = FALSE;
    stationX = STATION_START;
    nextEvent = levels[level].events;
    gap = nextEvent->gap << 2;
    solid = levels[level].solid;
    jumping = FALSE;
    jumpPos = 0;
    hits = 0;
    sdkStopSounds();
    reload = 0;
    clearAir();
    roverStart();
    drawSkyLine();
    buildHills();
    for (n = LCD_LINE_SIZE; n; n--) {
        buildColumn();
    }
}


// Counts the obstacles that are behind the rover now.
static void countPassed(void) {
    UCHAR   rear = left + roverX;

    while (passed != rear) {
        if (upper.columns[passed] || !(lower.columns[passed] & GROUND_LINE)) {
            passing = TRUE;
        } else if (passing) {
            passing = FALSE;
            addScore(SCORE_JUMPED);
        }
        passed++;
    }
}


// Moves the course by one frame.
static void advance(void) {
    UCHAR   n;

    for (n = STEP; n; n--) {
        buildColumn();
    }
    left += STEP;
    hills.first += STEP / 4;
    if (stationX != STATION_NONE) {
        stationX -= STEP;
        if (stationX <= -STATION_W) {
            stationX = STATION_NONE;
        }
    }
    if (jumping) {
        if (++jumpPos == JUMP_FRAMES) {
            jumping = FALSE;
        }
    }
}


// The shot forward hit the rock at ring column aColumn: it takes ROCK_BITE columns off its
// front, but nothing off a core.
static void hitRock(UCHAR aColumn) {
    UCHAR   n;

    while (upper.columns[(UCHAR)(aColumn - 1)]) {
        aColumn--;
    }
    for (n = ROCK_BITE; n && aColumn != head && upper.columns[aColumn] && !(upper.columns[aColumn] & CORE_MARK); n--, aColumn++) {
        upper.columns[aColumn] = 0;
        lower.columns[aColumn] &= (BYTE)~ROCK_LOWER;
    }
    if (aColumn == head ? !rock : !upper.columns[aColumn]) {
        addScore(SCORE_ROCK);
    } else if (aColumn != head && !(upper.columns[aColumn] & CORE_MARK)) {
        upper.columns[aColumn] = ROCK_CORNER;
    }
}


static void moveShots(void) {
    UCHAR   n, column;

    if (reload) {
        reload--;
    }
    if (dashY != OFF) {
        dashX += DASH_SPEED;
        if (dashX > DASH_END) {
            dashY = OFF;
        } else if (dashY >= 21) {               // as high as the rocks
            column = left + dashX;
            for (n = DASH_W; n; n--, column++) {
                if (upper.columns[column]) {
                    dashY = OFF;
                    hitRock(column);
                    break;
                }
            }
        }
    }
    for (n = 0; n < BOMBS && beamY != OFF; n++) {
        if (bombs[n].y != OFF && beamY < bombs[n].y + BOMB_H && bombs[n].y < beamY + BEAM_H + BEAM_SPEED
                && (UCHAR)(beamX + BEAM_W - 1 - bombs[n].x) < BEAM_W + BOMB_W - 1) {
            bombs[n].y = beamY = OFF;
        }
    }
    for (n = 0; n < DRIFTERS && beamY != OFF; n++) {
        if (beamY < DRIFTER_H + BEAM_SPEED && drifters[n].active && !drifters[n].burst
                && (UCHAR)(beamX + BEAM_W - 1 - drifters[n].x) < BEAM_W + DRIFTER_W - 1) {
            drifters[n].burst = BURST_FRAMES;
            beamY = OFF;
            addScore(SCORE_DRIFTER);
            sdkStartEventSound(effectDrifter, RANK_DRIFTER);
        }
    }
    if (beamY != OFF) {
        if (beamY < BEAM_SPEED) {
            beamY = OFF;
        } else {
            beamY -= BEAM_SPEED;
        }
    }
}


// Drops a bomb at column aX, if there is room for one more.
static void dropBomb(UCHAR aX, UCHAR aKind) {
    Bomb    *free = bombs;
    UCHAR   n;

    for (n = BOMBS; n; n--, free++) {
        if (free->y == OFF) {
            free->x = aX;
            free->y = BOMB_TOP;
            free->kind = aKind;
            return;
        }
    }
}


// The saucer and the hunter drop their bomb from ahead. It lands on the place of the rover, or on its
// front end if the rover has no room to brake: then a jump gets it over the bomb.
static void dropSaucer(Drifter *aDrifter) {
    if (aDrifter->x <= roverX + (roverX >= ROVER_MIN + BOMB_ROOM ? BOMB_LEAD : BOMB_LEAD_REAR)) {
        dropBomb(aDrifter->x + (DRIFTER_W - BOMB_W) / 2 + 1, BOMB_AHEAD);
        aDrifter->bombs = 0;
    }
}


// The crab comes from behind, where the shots do not reach it. Its first bomb lands on the place of
// the rover, the second one ahead of it: accelerate past both, or brake and get below the crab.
static void dropCrab(Drifter *aDrifter) {
    if (aDrifter->bombs == CRAB_BOMBS) {
        if (aDrifter->x + BOMB_LEAD < roverX) {
            return;
        }
        aDrifter->dropX = aDrifter->x + CRAB_SPACING;
    } else if (aDrifter->x < aDrifter->dropX) {
        return;
    }
    dropBomb(aDrifter->x + (DRIFTER_W - BOMB_W) / 2 + 1, BOMB_BEHIND);
    aDrifter->bombs--;
}


// The miner drops a mine on the ground ahead of the rover.
static void dropMiner(Drifter *aDrifter) {
    if (aDrifter->x <= roverX + MINE_LEAD) {
        dropBomb(aDrifter->x + (DRIFTER_W - BOMB_W) / 2 + 1, BOMB_MINE);
        aDrifter->bombs = 0;
    }
}


// A drifter crosses the sky at a constant speed.
static void moveDrifter(Drifter *aDrifter) {
    if (aDrifter->burst) {
        if (--aDrifter->burst == 0) {
            aDrifter->active = FALSE;
        }
        return;
    }
    if (aDrifter->kind == DRIFTER_CRAB) {
        aDrifter->x += DRIFTER_SPEED;
    } else {
        aDrifter->x -= aDrifter->kind == DRIFTER_HUNTER ? HUNTER_SPEED : DRIFTER_SPEED;
    }
    if (aDrifter->x > LCD_LINE_SIZE) {
        if (aDrifter->x <= DRIFTER_GONE) {
            aDrifter->active = FALSE;
        }
        return;
    }
    if (aDrifter->bombs) {
        if (aDrifter->kind == DRIFTER_CRAB) {
            dropCrab(aDrifter);
        } else if (aDrifter->kind == DRIFTER_MINER) {
            dropMiner(aDrifter);
        } else {
            dropSaucer(aDrifter);
        }
    }
}


static void moveDrifters(void) {
    UCHAR   n;

    for (n = 0; n < DRIFTERS; n++) {
        if (drifters[n].active) {
            moveDrifter(&drifters[n]);
        }
    }
}


// A mine that lands at screen column aX blows a crater, if there is enough free ground around it.
static void blowCrater(UCHAR aX) {
    UCHAR   from, column, n;

    if (aX > LCD_LINE_SIZE - MINE_W) {
        aX = (UCHAR)(LCD_LINE_SIZE - MINE_W);
    }
    from = left + aX;
    column = from - MINE_ROOM;
    for (n = 2 * MINE_ROOM + MINE_W; n && column != head; n--, column++) {
        if (upper.columns[column] || !(lower.columns[column] & GROUND_LINE)) {
            return;
        }
    }
    lower.columns[(UCHAR)(from - 1)] = GROUND_SOLID;        // the edges
    for (n = MINE_W - 1; n; n--) {
        lower.columns[from++] = 0x80;
    }
    lower.columns[from] = GROUND_SOLID;
}


static void moveBombs(void) {
    Bomb    *each = bombs;
    UCHAR   n;

    for (n = BOMBS; n; n--, each++) {
        if (each->y != OFF) {
            if (each->kind == BOMB_BEHIND) {
                each->x += BOMB_DRIFT;
            } else {
                each->x -= BOMB_DRIFT;
            }
            if (++each->y > BOMB_GROUND) {
                if (each->kind == BOMB_MINE) {
                    blowCrater(each->x - (MINE_W - BOMB_W) / 2);
                }
                each->y = OFF;
            }
        }
    }
}


// TRUE: a bomb hits the rover. A bomb that only grazes its front or rear does not count.
static BOOL hitFromAbove(void) {
    UCHAR   top = ROVER_TOP - (jumping ? jump[jumpPos] : 0);

    UCHAR   n;

    for (n = 0; n < BOMBS; n++) {
        if (bombs[n].y != OFF && bombs[n].y + BOMB_H > top + 1 && bombs[n].y < top + 8
                && (UCHAR)(roverX + ROVER_W - 1 - BOMB_GRAZE - bombs[n].x) < ROVER_W + BOMB_W - 1 - 2 * BOMB_GRAZE) {
            return TRUE;
        }
    }
    return FALSE;
}


// On the ground braking works at once, accelerating slowly, and without a key the rover stays where
// it is. In the air the jets work slowly in both directions, and without a key it keeps its momentum.
static void moveRover(UCHAR aPad) {
    jets = 0;
    if (jumping) {
        if (aPad & PAD_BACK) {
            jets = PAD_BACK;
            if (roverSpeed > -SPEED_BRAKE) {
                roverSpeed -= JET_POWER;
            }
        } else if (aPad & PAD_AHEAD) {
            jets = PAD_AHEAD;
            if (roverSpeed < SPEED_AHEAD) {
                roverSpeed += JET_POWER;
            }
        }
    } else if (aPad & PAD_BACK) {
        roverSpeed = -SPEED_BRAKE;
    } else if (aPad & PAD_AHEAD) {
        if (roverSpeed < 0) {
            roverSpeed = 0;
        }
        if (roverSpeed < SPEED_AHEAD) {
            roverSpeed += ACCELERATION;
        }
    } else if (roverSpeed >= SLOWING) {
        roverSpeed -= SLOWING;
    } else if (roverSpeed <= -SLOWING) {
        roverSpeed += SLOWING;
    } else {
        roverSpeed = 0;
    }
    roverPos += roverSpeed;
    if (roverPos < ROVER_MIN * PART) {
        roverPos = ROVER_MIN * PART;
        roverSpeed = 0;
        jets = 0;
    } else if (roverPos > ROVER_MAX * PART) {
        roverPos = ROVER_MAX * PART;
        roverSpeed = 0;
        jets = 0;
    }
    roverX = (UCHAR)(roverPos / PART);
}


// One key shoots in both directions. A direction whose last shot still flies is left out.
static void shoot(UCHAR aPad) {
    UCHAR   top = ROVER_TOP - (jumping ? jump[jumpPos] : 0);

    if (reload || !(aPad & PAD_FIRE) || (beamY != OFF && dashY != OFF)) {
        return;
    }
    if (beamY == OFF) {
        beamX = roverX + BEAM_ROOF;
        beamY = top > BEAM_H ? top - BEAM_H : 0;
    }
    if (dashY == OFF) {
        dashX = roverX + ROVER_W;
        dashY = top + 4;
    }
    reload = RELOAD_FRAMES;
    sdkStartEventSound(effectShot, RANK_SHOT);
}


// After a drive or in a pause: the key that goes on or back, as in aKeys and aButtons. The player may still be
// firing or jumping, so keys and buttons have no effect for the first second.
static UCHAR waitAfterDrive(const UCHAR *aKeys, const GamepadToKey *aButtons) {
    sdkWaitInput(noKeys, NULL, TRUE, TICKS_PER_SECOND);
    return sdkWaitInput(aKeys, aButtons, TRUE, WAIT_NO_LIMIT);
}


// TRUE: the station drives the rover, out of the gate or into it.
static BOOL inStation(void) {
    return arriving || (stationX != STATION_NONE && stationX + STATION_W > roverX);
}


// Drives the level. DRIVE_...
static UCHAR drive(void) {
    BOOL    wantJump = FALSE;
    BOOL    mayFire;                        // the button that started the drive must be up before it shoots

    sdkStartControls(keys);
    sdkClearControls();
    sdkPollControlsFull();
    mayFire = !(sdkControlsHeld & PAD_FIRE);
    sdkClearScreen();
    startDrive();
    sdkStartControls(keys);                 // the key that started the drive does not count
    sdkStartFrame();
    for (;;) {
        sdkClearControls();
        if ((drawFrame() || hitFromAbove()) && !arriving) {
            crashed();
            if (!rovers) {
                return DRIVE_LOST;
            }
            sdkStartFrame();
        } else {
            sdkPollControlsFull();          // a short press between drawing and sound counts as well
            sdkSetBackgroundSound(jets ? effectJet : NULL);
            sdkPlaySoundFrame();
        }

        // The rest of the frame: keys.
        do {
            sdkPollControlsFull();
        } while (sdkReadFrameTicks() < PERIOD);
        sdkStartFrame();
        if (BREAKCHK() || (sdkControlsDown & PAD_LEAVE)) {
            return DRIVE_BREAK;
        }
        if (!(sdkControlsHeld & PAD_FIRE)) {
            mayFire = TRUE;
        } else if (!mayFire) {
            sdkControlsHeld &= ~PAD_FIRE;
        }

        if (arriving && stationX + STATION_INSIDE <= roverX) {
            return DRIVE_ARRIVED;
        }
        if (inStation()) {
            sdkControlsHeld &= ~(PAD_JUMP | PAD_FIRE | PAD_BACK | PAD_AHEAD);
            sdkControlsDown &= ~(PAD_JUMP | PAD_FIRE | PAD_BACK | PAD_AHEAD);
        }

        if ((sdkControlsDown & PAD_JUMP) && (!jumping || jumpPos >= JUMP_FRAMES - JUMP_EARLY)) {
            wantJump = TRUE;
        }
        if (sdkControlsDown & PAD_SOUND) {
            setSoundOff(!soundOff);
        }
        if (sdkControlsDown & PAD_PAUSE) {            // the next frame draws over it
            sdkPrintLine(0, "PAUSE  Any key = go on");
            if (waitAfterDrive(NULL, anyButton) == KEY_BREAK) {
                return DRIVE_BREAK;
            }
            sdkStartControls(keys);
            mayFire = FALSE;
            skyUsed = TRUE;
            sdkStartFrame();
            continue;
        }

        // A jump asked for just before the landing starts there.
        if (wantJump && !jumping) {
            jumping = TRUE;
            jumpPos = 0;
            sdkStartEventSound(effectJump, RANK_JUMP);
            wantJump = FALSE;
        }
        moveRover((UCHAR)sdkControlsHeld);
        advance();
        moveShots();
        moveDrifters();
        moveBombs();
        countPassed();
        shoot((UCHAR)sdkControlsHeld);
    }
}


// Draws a page of text. The first line is the heading: reversed, in the middle.
static void drawText(const CHAR *aHeading, const CHAR *aLine1, const CHAR *aLine2, const CHAR *aLine3) {
    UCHAR   length;

    for (length = 0; aHeading[length]; length++) {
    }
    sdkClearScreen();
    CRSRSET((LCD_COLUMNS - length) >> 1, 0);
    PRTASTR(STR_TERM, (const BYTE *)aHeading);
    RVSCHR(0, 0, LCD_COLUMNS);
    sdkPrintLine(1, aLine1);
    sdkPrintLine(2, aLine2);
    sdkPrintLine(3, aLine3);
}


// "Score" and the score without leading zeros, SCORE_TEXT characters.
#define SCORE_TEXT  (6 + SCORE_DIGITS)
static const CHAR *scoreText(CHAR *aBuf) {
    CHAR    *dest = putText(aBuf, "Score ");
    CHAR    blank = ' ';
    UCHAR   n;

    splitScore();
    for (n = 0; n < SCORE_DIGITS; n++) {
        if (scoreDigits[n] || n == SCORE_DIGITS - 1) {
            blank = '0';
        }
        *dest++ = blank + scoreDigits[n];
    }
    *dest = 0;
    return aBuf;
}


// "Level n: name" of the current level.
static const CHAR *levelText(CHAR *aBuf) {
    *putText(putText(putNumber(putText(aBuf, "Level "), level + 1), " "), levels[level].name) = 0;
    return aBuf;
}


// Score and rovers in one line, new rovers apart: 2+1.
static void scoreLine(CHAR *aBuf) {
    CHAR    *dest;

    scoreText(aBuf);
    dest = putText(&aBuf[SCORE_TEXT], "   Rovers ");
    *dest++ = '0' + roversLeft;
    if (rovers != roversLeft) {
        *dest++ = '+';
        *dest++ = '0' + rovers - roversLeft;
    }
    *dest = 0;
}


// Draws a page of text, plays the fanfare from note aNote on and waits for ENTER or BREAK. Returns the key.
// The fanfare: G C E G, E G for the last level, its end for a checkpoint.
#define NOTES           6
#define NOTE_CHECKPOINT 4
static UCHAR showText(const CHAR *aHeading, const CHAR *aLine1, const CHAR *aLine2, UCHAR aNote) {
    // Tone and duration of SOUT, the duration in fourths. 0.16 s each, at last 0.8 s.
    static const UCHAR notes[NOTES][2] = {{143, 16}, {105, 21}, {82, 26}, {68, 31}, {82, 26}, {68, 157}};
    drawText(aHeading, aLine1, aLine2, "Press ENTER");
    if (!soundOff) {
        for (; aNote < NOTES; aNote++) {
            SOUT(notes[aNote][0], (USHORT16)notes[aNote][1] << 2);
        }
    }
    return waitAfterDrive(pageKeys, pageButtons);
}


// Drives from the current level on with aRovers, until the rovers are lost, all levels are done or BREAK.
static void play(UCHAR aRovers) {
    CHAR    line1[TEXT_SIZE], line2[TEXT_SIZE];
    const CHAR *heading;
    UCHAR   end, note, n;

    rovers = aRovers;
    score = 0;
    do {
        end = drive();
        roversLeft = rovers;
        if (end == DRIVE_BREAK) {
            return;
        }
        if (end == DRIVE_LOST) {
            showText("GAME OVER", levelText(line1), scoreText(line2), NOTES);
            return;
        }
        if (!hits) {
            addScore(SCORE_CLEAN);
            if (level >= STAGE && rovers < ROVERS_MAX) {
                rovers++;
            }
        }
        if (++level == levelCount) {
            level = 0;
            for (n = rovers; n; n--) {
                addScore(SCORE_ROVER);
            }
            scoreLine(line2);
            showText("CONGRATULATIONS!", "All 16 stations reached!", line2, 0);
            return;
        }
        heading = hits ? "Station reached" : "Station - no crash: +500";
        note = NOTES;
        if (!(level & (STAGE - 1))) {
            heading = hits ? "Checkpoint reached" : "Checkpoint! No crash: +500";
            note = NOTE_CHECKPOINT;
            if (rovers < ROVERS) {          // else a new game from here would be better
                rovers = ROVERS;
            }
            if (!godMode && level > reached) {
                SET_REACHED(level);
            }
        }
        scoreLine(line2);
    } while (showText(heading, line2, levelText(line1), note) != KEY_BREAK);
}


// The choice of the level. Returns the key.
static UCHAR chooseLevel(void) {
    // The cursor keys, the character set has no such arrows.
    static const BYTE arrows[] = {0x08, 0x1C, 0x3E, 0x7F, 0x00, 0x00, 0x00, 0x7F, 0x3E, 0x1C, 0x08};
    CHAR    line[TEXT_SIZE];

    drawText(godMode ? "GOD MODE" : "MOON ROVER", levelText(line), "Checkpoint:   Start:ENTER",
             soundOff ? "Pause:P Sound:S End:BREAK" : "Pause:P Mute:S End:BREAK");
    SAVELCD(2, upper.columns);                      // the ring is free between the drives
    memcpy(&upper.columns[11 * 6], arrows, sizeof arrows);
    LOADLCD(2, upper.columns);
    return sdkWaitInput(NULL, choiceButtons, TRUE, WAIT_NO_LIMIT);
}


void main(void) {
    UCHAR   key = KEY_NONE;
    UCHAR   step;
    BOOL    beepOff = PEEK8(MODEF) & 0x01;  // BEEP OFF set in BASIC

    soundOff = beepOff;
    hills.line = 1;
    upper.line = 2;
    lower.line = 3;
    sdkStartTicks();
    sdkDetectGamepad();
    if (!screen[1][0]) {                    // no hills there yet: the title picture is still complete
        sdkLoadLcd(&screen[0][0], LCD_ALL_LINES);
        key = sdkWaitInput(NULL, anyButton, TRUE, WAIT_NO_LIMIT);
    }
    level = reached;
    while (key != KEY_BREAK && (key = chooseLevel()) != KEY_BREAK) {    // BREAK in the picture is the end too
        step = godMode ? 1 : STAGE;
        if (key == KEY_LEFT || key == KEY_4) {
            if (level) {
                level -= step;
            }
        } else if (key == KEY_RIGHT || key == KEY_6) {
            if (level < (godMode ? (UCHAR)(levelCount - 1) : reached)) {
                level += step;
            }
        } else if (key == 'S') {
            setSoundOff(!soundOff);
        } else if (key == 'C' && !godMode) {
            level = levelCount - STAGE;
            play(ROVERS_MAX);
            if (level > reached) {          // the cheat opens no checkpoint
                level = reached;
            }
        } else if (key == 'G') {
            godMode = !godMode;
            if (!godMode) {
                level = reached;
            }
        } else if (key == KEY_ENTER) {
            play(ROVERS);
            if (!godMode) {
                level &= (UCHAR)~(STAGE - 1);
            }
        }
    }
    BONOFF(beepOff);
    sdkStopTicks();
    sdkWaitKeyRelease();
    sdkClearScreen();
}
