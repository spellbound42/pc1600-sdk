/*-------------------------------------------------------------------------
;  KUIPER BELT for the SHARP PC-1600
;  (c) spellbound
;
;  A ship drifts between chunks that break up when they are hit. The tables come
;  first, then the behaviour that no table describes. See engine2d/engine.h of the SDK.
--------------------------------------------------------------------------*/

#include <string.h>
#include "PC1600.h"
#include "engine2d/engine.h"
#include "engine2d/breakable.h"
#include "engine2d/edges.h"
#include "engine2d/motion.h"
#include "engine2d/spawning.h"
#include "effects.h"
#include "journey.h"
#include "pictures.h"
#include "screens.h"

#define PERIOD      6                       // ticks per frame: 10.7 frames per second

#define SHIPS       3                       // at the start of a game
#define SHIPS_MAX   5
#define SHIP_POINTS 1000                    // for each one left at the end of the journey
#define REST        10                      // frames between two waves
#define IRON_HITS   3                       // that break an iron
#define RISE_MAX    128                     // of the pieces of asteroids, 1/256 dots per frame
#define ENEMY_TIME  205                     // frames of a wave in which enemies appear, two of each kind
#define SHIP_MARGIN 1                       // dots at each side of the ship that nothing hits: it is a slim triangle
#define ONCE        100                     // frames to the next shot of a saucer, it is gone by then
#define SAUCER_LOWEST 27                    // top line of a saucer: all of it is seen, with a line free below

#define THRUST      (CTL_UP | CTL_TL | CTL_EAST)
#define FIRE        (CTL_SOUTH | CTL_TR)
#define ABORT       CTL_START               // as BREAK
#define PAUSE       CTL_EXTRA1              // these two on the keys only
#define SOUND       CTL_EXTRA2

static const KeyToControl keys[] = {
    {KEYMTX_S, SOUND},
    {KEYMTX_4, CTL_LEFT},
    {KEYMTX_8, CTL_UP},
    {KEYMTX_P, PAUSE},
    {KEYMTX_SPACE, CTL_SOUTH},
    {KEYMTX_6, CTL_RIGHT},
    {0}
};

// --- Objects ---

static Object   ship;
static Object   shots[4];
static Object   asteroids[12];
static Object   saucer;
static Object   hunter;
static Object   enemyShots[2];
static Object   flame;

enum { SHIP, SHOTS, ASTEROIDS, SAUCER, HUNTER, ENEMY_SHOTS, FLAME };    // in the order of gameGroups
const Group gameGroups[] = {
    {&ship, 1},
    {shots, 4},
    {asteroids, 12},
    {&saucer, 1},
    {&hunter, 1},
    {enemyShots, 2},
    {&flame, 1},
    {NULL, 0}
};

// --- Types ---

static void steer(Object *aShip);
static void steerFresh(Object *aShip);
static void leave(Object *aShip);
static void endSafety(Object *aShip);
static void fire(Object *aSaucer);
static void hunt(Object *aHunter);
static void playBurst(Object *aBurst);
static void drift(Object *aPiece);
static void hitAsteroid(Object *aShot, Object *aAsteroid);
static void crash(Object *aShip, Object *aOther);

static const ObjectType burstType = {
    .dots = burstDots, .width = 7, .height = 7, .strips = 1,
    .life = 6, .flags = OBJECT_SAFE,
    .every = 1, .act = playBurst
};

static const Breakable shipBreak = {
    .sound = effectCrash, .rank = 3, .becomes = &burstType, .pieces = 1, .group = SHIP
};
static const ObjectType shipType = {
    .dots = shipDots, .width = 7, .height = 7, .strips = 1,
    .edge = sdkWrapObject,
    .every = 1, .act = steer,
    .info = &shipBreak
};
static const ObjectType freshType = {       // a new ship, blinks and is safe for 3 seconds
    .dots = shipDots, .width = 7, .height = 7, .strips = 1,
    .life = 33, .flags = OBJECT_SAFE, .edge = sdkWrapObject, .end = endSafety,
    .every = 1, .act = steerFresh
};
static const ObjectType leavingType = {     // in the final scene
    .dots = shipDots, .width = 7, .height = 7, .strips = 1,
    .dx = DOTS(1), .flags = OBJECT_SAFE,
    .every = 1, .act = leave
};
static const ObjectType flameType = {
    .dots = flameDots, .width = 7, .height = 7, .strips = 1,
    .life = 2, .flags = OBJECT_SAFE
};
static const ObjectType shotType = {
    .dots = shotDots, .width = 2, .height = 2, .strips = 1,
    .life = 14, .edge = sdkWrapObject
};

static const Breakable smallBreak = {
    .points = 100, .sound = effectAsteroid, .rank = 1
};
static const ObjectType smallType = {
    .dots = smallDots, .width = 5, .height = 5, .strips = 1,
    .edge = sdkWrapObject,
    .every = 1, .act = drift,
    .info = &smallBreak
};
static const Breakable midBreak = {
    .points = 50, .sound = effectAsteroid, .rank = 1, .becomes = &smallType, .pieces = 2, .group = ASTEROIDS,
    .scatter = 3
};
static const ObjectType midType = {
    .dots = midDots, .width = 8, .height = 8, .strips = 1,
    .edge = sdkWrapObject,
    .every = 1, .act = drift,
    .info = &midBreak
};
static const Breakable bigBreak = {
    .points = 20, .sound = effectAsteroid, .rank = 1, .becomes = &midType, .pieces = 2, .group = ASTEROIDS,
    .scatter = 2
};
static const ObjectType bigType = {
    .dots = bigDots, .width = 14, .height = 12, .strips = 2,
    .edge = sdkWrapObject,
    .info = &bigBreak
};

static const Breakable splinterBreak = {
    .points = 100, .sound = effectAsteroid, .rank = 1
};
static const ObjectType splinterType = {
    .dots = splinterDots, .width = 5, .height = 5, .strips = 1,
    .edge = sdkWrapObject,
    .every = 1, .act = drift,
    .info = &splinterBreak
};
static const Breakable iceBreak = {
    .points = 50, .sound = effectIce, .rank = 1, .becomes = &splinterType, .pieces = 4, .group = ASTEROIDS,
    .scatter = 4
};
static const ObjectType iceType = {
    .dots = iceDots, .width = 11, .height = 8, .strips = 1,
    .edge = sdkWrapObject,
    .info = &iceBreak
};

static const Breakable ironBreak = {        // with the last hit, see hitAsteroid
    .points = 150, .sound = effectAsteroid, .rank = 1
};
static const ObjectType ironType = {
    .dots = ironDots, .width = 7, .height = 7, .strips = 1,
    .edge = sdkWrapObject,
    .info = &ironBreak
};

static const Breakable saucerBreak = {
    .points = 200, .sound = effectSaucer, .rank = 2, .becomes = &burstType, .pieces = 1, .group = SAUCER
};
static const ObjectType saucerType = {      // to the right
    .dots = saucerDots, .width = 9, .height = 4, .strips = 1,
    .dx = DOTS(2),
    .every = 8, .act = fire,
    .info = &saucerBreak
};
static const ObjectType leftSaucerType = {  // to the left
    .dots = saucerDots, .width = 9, .height = 4, .strips = 1,
    .dx = DOTS(-2),
    .every = 8, .act = fire,
    .info = &saucerBreak
};
static const Breakable hunterBreak = {
    .points = 300, .sound = effectSaucer, .rank = 2, .becomes = &burstType, .pieces = 1, .group = HUNTER
};
static const ObjectType hunterType = {
    .dots = hunterDots, .width = 5, .height = 5, .strips = 1,
    .edge = sdkWrapObject,
    .every = 1, .act = hunt,
    .info = &hunterBreak
};
static const ObjectType enemyType = {
    .dots = shotDots, .width = 2, .height = 2, .strips = 1,
    .life = 28                              // 84 dots, more than half the screen
};

// The kinds of asteroids in the order of the waves
static const ObjectType *const asteroidTypes[KINDS] = {&bigType, &iceType, &ironType};

// --- What touches what, what appears when ---

const Contact gameContacts[] = {
    {SHOTS, ASTEROIDS, hitAsteroid},
    {SHOTS, SAUCER, sdkBreakBoth},
    {SHIP, ASTEROIDS, crash},
    {SHIP, SAUCER, crash},
    {SHIP, ENEMY_SHOTS, crash},
    {SHOTS, HUNTER, sdkBreakBoth},
    {SHIP, HUNTER, crash},
    {NO_GROUP}
};

#define SAUCER_ROW(aType, aX)   {.every = 100, .group = SAUCER, .type = &aType, .x = aX, .y = DOTS(1), \
                                 .spreadY = 31}
#define HUNTER_ROW(aX)          {.every = 95, .group = HUNTER, .type = &hunterType, .x = aX, .y = DOTS(6), \
                                 .spreadY = 15}

// The enemies from the left and from the right. A saucer is gone after 82 frames, before the next hunter.
// Each of the tables holds three, one for each kind of wave.
static const Spawn fromLeft[] = {
    SAUCER_ROW(saucerType, DOTS(-8)), {0},
    SAUCER_ROW(saucerType, DOTS(-8)), HUNTER_ROW(DOTS(-4)), {0}
};
static const Spawn fromRight[] = {
    SAUCER_ROW(leftSaucerType, DOTS(LCD_LINE_SIZE - 1)), {0},
    SAUCER_ROW(leftSaucerType, DOTS(LCD_LINE_SIZE - 1)), HUNTER_ROW(DOTS(LCD_LINE_SIZE - 1)), {0}
};
static const UCHAR firstRow[] = {0, 0, 3, 2};       // NONE, SAUCERS, HUNTERS, BOTH

// --- Behaviour ---

static UCHAR    heading;                    // of the ship, 0-31: twice as fine as those of the engine
static UCHAR    turnTime;                   // frames since a key to turn went down
static UCHAR    flicker;                    // 0 = the long pictures of the flame, 16 = the short ones
static UCHAR    lives;                      // with the ship that flies
static UCHAR    stage;                      // 0-based
static UCHAR    wave;                       // the next one of the stage
static UCHAR    rest;                       // frames until it comes
static UCHAR    enemies;                    // of this wave, as in the table
static UCHAR    enemyTime;                  // frames in which they still appear
static BOOL     cleared;                    // the stage is done
static BOOL     unhurt;                     // no ship was hit in it: one more
static USHORT16 lastScore;                  // of the frame before
static BOOL     leaving;                    // the final scene
static BOOL     godMode;                    // for tests: all stages, a lost ship costs nothing

// The highest stage reached and the highest score. const puts them behind the code, where the start does not clear
// them: they last as long as the program is in memory. volatile: the compiler must not take them for 0.
static const volatile UCHAR reached = 0;
static const volatile USHORT16 best = 0;
#define SET_REACHED(aStage) (*(volatile UCHAR *)&reached = (aStage))
#define SET_BEST(aScore)    (*(volatile USHORT16 *)&best = (aScore))

// Adds to the speed along one of the 32 headings, half of it along each of the two nearest of the engine.
// aAmount as sdkAccelerateObject, for a half.
static void push(Object *aObject, UCHAR aHeading, SHORT8 aAmount) {
    sdkAccelerateObject(aObject, aHeading >> 1, aAmount);
    sdkAccelerateObject(aObject, ((aHeading + 1) >> 1) & 15, aAmount);
}

static void addShot(UCHAR aGroup, const ObjectType *aType, const Object *aFrom, UCHAR aHeading, SHORT8 aAmount) {
    Object  *shot = sdkAddObject(aGroup, aType, aFrom->x + DOTS(3), aFrom->y + DOTS(2));

    if (shot) {
        push(shot, aHeading, aAmount);
        sdkStartEventSound(effectShot, 0);
    }
}

// The flame moves with the ship, and in this first step also behind it. Long and short in turn.
static void addFlame(void) {
    sdkAddObject(FLAME, &flameType, ship.x, ship.y);
    flame.dx = ship.dx;
    flame.dy = ship.dy;
    push(&flame, heading, -48);
    flame.image = (heading >> 1) + flicker;
    flicker ^= 16;
}

static void slowDownWay(SHORT16 *aSpeed) {
    *aSpeed -= *aSpeed / 16;
}

static void slowDown(Object *aObject) {
    slowDownWay(&aObject->dx);
    slowDownWay(&aObject->dy);
}

static void steer(Object *aShip) {
    UCHAR   turn = 2;                       // a held key turns fast

    if (sdkControlsDown & (CTL_LEFT | CTL_RIGHT)) {
        turnTime = 0;
        turn = 1;                           // a tap turns by one heading
    } else if (!turnTime) {
        turnTime = 1;
        turn = 0;                           // it may still be a tap
    }
    if (sdkControlsHeld & CTL_LEFT) {
        heading -= turn;
    }
    if (sdkControlsHeld & CTL_RIGHT) {
        heading += turn;
    }
    heading &= 31;
    if (sdkControlsHeld & THRUST) {
        push(aShip, heading, 2);
    }
    slowDown(aShip);
    ship.image = heading;
    flame.type = NULL;
    if (sdkControlsHeld & THRUST) {
        addFlame();
    }
    if (sdkControlsDown & FIRE) {
        addShot(SHOTS, &shotType, aShip, heading, 40);
    }
}

static void steerFresh(Object *aShip) {
    steer(aShip);
    if (ship.life & 2) {
        ship.image = NO_IMAGE;
    }
}

static void leave(Object *aShip) {
    sdkAccelerateObject(aShip, 0, 1);
    addFlame();
}

static void endSafety(Object *aShip) {
    sdkChangeObjectType(aShip, &shipType);
}

// The heading from an object to the ship, straight across the field, in 32 steps as that of the ship
static UCHAR findShip(const Object *aFrom) {
    UCHAR   x = DOT_X(&ship);
    UCHAR   y = DOT_Y(&ship);
    UCHAR   part = DOT_X(aFrom);
    BOOL    left = x < part;
    BOOL    up;
    BOOL    steep;
    UCHAR   turn = 0;                       // from the nearer axis, 4 = 45 degrees

    x -= part;
    part = DOT_Y(aFrom);
    up = y < part;
    y -= part;
    if (left) {
        x = -x;
    }
    if (up) {
        y = -y;
    }
    steep = y > x;
    if (steep) {
        part = x;
        x = y;
        y = part;
    }
    part = (y << 2) + ((UCHAR)(x + y) >> 1);        // 4.5 y / x + 0.5 is the angle, at most 7 degrees off
    x |= 1;                                         // never 0, the loop would not end
    while (part >= x) {
        part -= x;
        turn++;
    }
    if (steep) {
        turn = 8 - turn;
    }
    if (left) {
        turn = 16 - turn;
    }
    return (up ? -turn : turn) & 31;
}

// At the ship, so it has to move, in the first stage at random. A flight takes 82 frames: up to the third stage
// the saucer shoots only once, who gets away is safe. Then the pause becomes shorter with each stage.
static void fire(Object *aSaucer) {
    UCHAR   heading = sdkRandomByte() & 31;
    UCHAR   pause = 16;

    if (stage) {
        heading = findShip(aSaucer);
        pause = 52 - (stage << 2);
        if (stage == 1) {
            heading &= 30;                  // not as exactly yet
        }
        if (stage <= 2) {
            pause = ONCE;
        }
    }
    saucer.untilAct = pause;                // there is only one
    addShot(ENEMY_SHOTS, &enemyType, aSaucer, heading, 24);
}

// The same friction as the ship and half its thrust, so it is half as fast at most. Asteroids do not harm it. It shoots
// 8 frames after it appears and then every 32, in the 16 directions in which it flies.
static void hunt(Object *aHunter) {
    UCHAR   heading = findShip(aHunter) & 30;

    if ((++hunter.data & 31) == 8) {        // counts its frames, 0 at first
        addShot(ENEMY_SHOTS, &enemyType, aHunter, heading, 24);
    }
    sdkAccelerateObject(aHunter, heading >> 1, 2);
    slowDown(aHunter);
}

static void playBurst(Object *aBurst) {
    aBurst->image = aBurst->life > 3 ? 1 : 2;
}

// The asteroids drift along the belt: pieces rise and sink slowly, so they seldom change from the lower edge to the
// upper one. Only an iron keeps the way it was pushed.
static void drift(Object *aPiece) {
    SHORT16 dy = aPiece->dy;

    if (dy > RISE_MAX) {
        dy = RISE_MAX;
    } else if (dy < -RISE_MAX) {
        dy = -RISE_MAX;
    }
    aPiece->dy = dy;
}

static void pushOn(SHORT16 *aSpeed, SHORT16 aShotSpeed) {
    *aSpeed += aShotSpeed >> 2;
}

// An iron takes some hits. Until then each one pushes it on, its picture counts them.
static void hitAsteroid(Object *aShot, Object *aAsteroid) {
    aShot->type = NULL;
    if (aAsteroid->type == &ironType && ++aAsteroid->image < IRON_HITS) {
        pushOn(&aAsteroid->dx, aShot->dx);
        pushOn(&aAsteroid->dy, aShot->dy);
        sdkStartEventSound(effectIron, 1);
    } else {
        sdkBreakObject(aAsteroid);
    }
}

// TRUE: only the margin of the ship touches the other object. In one direction, aGap = ship - other.
static BOOL isGraze(UCHAR aGap, UCHAR aSize) {
    return (UCHAR)(aGap + 6 - SHIP_MARGIN) >= (UCHAR)(aSize + 6 - 2 * SHIP_MARGIN);
}

static void crash(Object *aShip, Object *aOther) {
    if (isGraze(DOT_X(&ship) - DOT_X(aOther), aOther->type->width)) {
        return;
    }
    if (isGraze(DOT_Y(&ship) - DOT_Y(aOther), aOther->type->height)) {
        return;
    }
    if (aOther->type != &ironType) {
        sdkBreakObject(aOther);
    }
    unhurt = FALSE;
    sdkBreakObject(aShip);
}

static void startShip(void) {
    heading = 24;
    sdkAddObject(SHIP, &freshType, DOTS(74), DOTS(12));
    ship.image = heading;
}

// The final scene, the only dark picture: stars and objects are drawn as usual, then all dots change.
static void drawScene(void) {
    BYTE    *dots;

    for (dots = &screen[0][5]; dots < &screen[LCD_LINES][0]; dots += 37) {
        *dots = 1 << ((UCHAR)(USHORT16)dots & 7);
    }
    sdkDrawObjects(&screen[0][0]);
    for (dots = &screen[0][0]; dots < &screen[LCD_LINES][0]; dots++) {
        *dots = ~*dots;
    }
}

// The score stays at its highest value: a smaller one than before has run over.
static void limitScore(void) {
    if (sdkScore < lastScore) {
        sdkScore = 0xFFFF;
    }
    lastScore = sdkScore;
}

static void addShipPoints(void) {
    UCHAR   n;

    for (n = lives; n; n--) {
        sdkScore += SHIP_POINTS;
        limitScore();
    }
}

static void drawGame(void) {
    USHORT16 rest;
    UCHAR   n;

    limitScore();
    rest = sdkScore;
    for (n = 5; n; n--) {
        memcpy(&screen[0][4 * n - 4], &digitDots[(UCHAR)(rest % 10) * 3], 3);
        rest /= 10;
    }
    for (n = lives - 1; n; n--) {
        memset(&screen[0][LCD_LINE_SIZE - 3 * n], 0x0F, 2);
    }
    sdkDrawObjects(&screen[0][0]);
}

void gameDraw(void) {
    memset(screen, 0, sizeof screen);
    if (leaving) {
        drawScene();
    } else {
        drawGame();
    }
    sdkLoadLcd(&screen[0][0], LCD_ALL_LINES);
}

// The asteroids drift in from the side that is further from the ship, and away from the other one: the sides are
// connected.
static void addWave(void) {
    const Stage *here = &stages[stage];
    const UCHAR *counts = here->waves[wave];
    const ObjectType *type;
    Object  *asteroid;
    UCHAR   kind, n, chance, direction;
    BOOL    right = (UCHAR)(DOT_X(&ship) + 7) < LCD_LINE_SIZE / 2 + 4;     // + 7: it may stick out at the left

    enemies = counts[ENEMIES];
    enemyTime = ENEMY_TIME;
    sdkResetSpawning();
    wave++;                                 // not in the index: SDCC 4.2.0 then loses the address of the table
    for (kind = 0; kind < KINDS; kind++) {
        type = asteroidTypes[kind];
        for (n = counts[kind]; n; n--) {
            chance = sdkRandomByte();
            direction = (chance & 3) + ((chance >> 2) & 1) - 2;             // -2 to 2, 0 = straight on
            asteroid = sdkAddObject(ASTEROIDS, type, (right ? LCD_LINE_SIZE - 1 : 1 - type->width) << 8,
                                    ((chance >> 3) - 6) << 8);
            sdkAccelerateObject(asteroid, (right ? direction + 8 : direction) & 15, here->speed);  // there is room
        }
    }
}

// FALSE: BREAK
static BOOL pause(void) {
    sdkPrintLine(0, "PAUSE  Any key = go on");         // the next frame draws over it
    if (waitInPause() == KEY_BREAK) {
        return FALSE;
    }
    sdkStartControls(keys);
    sdkStartFrame();
    return TRUE;
}

static void switchSound(void) {             // without it the effects are silent and take the same time
    BONOFF(!IS_SOUND_OFF);
}

BOOL gameUpdate(void) {
    sdkSetBackgroundSound(flame.type ? effectJet : NULL);
    if (sdkControlsDown & SOUND) {
        switchSound();
    }
    if (sdkControlsDown & ABORT) {
        return FALSE;
    }
    if (leaving) {
        if (!ship.type) {
            return FALSE;
        }
        return TRUE;
    }
    if ((sdkControlsDown & PAUSE) && !pause()) {
        return FALSE;
    }
    if (enemies && enemyTime && !hunter.type) {     // the timetable waits for the hunter, so it never meets a saucer
        enemyTime--;
        sdkSpawnObjects(&(sdkRandomByte() & 1 ? fromLeft : fromRight)[firstRow[enemies]]);
        if (DOT_Y(&saucer) > SAUCER_LOWEST) {
            DOT_Y(&saucer) -= 16;           // the table spreads by powers of 2 only
        }
    }
    if (!ship.type) {
        if (!godMode && !--lives) {
            return FALSE;
        }
        startShip();
    }
    if (!sdkIsGroupEmpty(ASTEROIDS)) {
        rest = REST;
    } else if (rest) {
        rest--;
    } else if (wave < WAVES) {
        addWave();
    } else {
        cleared = TRUE;
        return FALSE;
    }
    return TRUE;
}

// Flies through the current stage. TRUE: it is done, else the ships are lost or it was BREAK.
static BOOL fly(void) {
    sdkResetEngine2D();
    wave = rest = enemies = 0;
    cleared = FALSE;
    unhurt = TRUE;
    startShip();
    sdkStartControls(keys);
    sdkRunEngine2D(PERIOD);
    return cleared;
}

// The ship flies out of the belt, from the sun past the five places.
static void showScene(void) {
    static const struct {
        const ObjectType *type;
        UCHAR   x, y;
    } places[] = {
        {&ironType, 4, 13}, {&bigType, 32, 18}, {&midType, 58, 3}, {&iceType, 80, 22}, {&smallType, 106, 4},
        {&midType, 132, 21}, {NULL}
    };
    UCHAR   n;

    sdkResetEngine2D();
    for (n = 0; places[n].type; n++) {
        sdkAddObject(ASTEROIDS, places[n].type, places[n].x << 8, places[n].y << 8);
    }
    sdkAddObject(SHIP, &leavingType, DOTS(12), DOTS(13));
    heading = 0;
    leaving = TRUE;
    sdkRunEngine2D(PERIOD);
    leaving = FALSE;
}

// The game is over. TRUE: its score is a new record.
static BOOL keepScore(void) {
    if (godMode || sdkScore <= best) {
        return FALSE;
    }
    SET_BEST(sdkScore);
    return TRUE;
}

// A game from the current stage on. After the last one it goes on with the first.
static void play(void) {
    const CHAR *heading;
    UCHAR   more;
    BOOL    record;

    sdkSetRandomSeed((USHORT16)sdkRandomByte() << 8 | sdkTicks);    // the moment of the key
    sdkScore = lastScore = 0;
    lives = SHIPS;
    do {
        if (!fly()) {
            record = keepScore();
            if (!lives) {
                setStageText(TEXT1, "", stage);
                setBestText(TEXT2, best);
                showPage(record ? "GAME OVER - NEW RECORD!" : "GAME OVER");
            }
            return;
        }
        more = unhurt && lives < SHIPS_MAX;
        if (++stage == STAGES) {
            stage = 0;
            addShipPoints();
            record = keepScore();
            showScene();
            playFanfare();
            setText(TEXT1, record ? "New record!" : "The belt is behind you!");
            setShipsText(TEXT2, lives, more);
            heading = "CONGRATULATIONS!";
        } else {
            if (!godMode && stage > reached) {
                SET_REACHED(stage);
            }
            setShipsText(TEXT1, lives, more);
            setStageText(TEXT2, "Next: ", stage);
            heading = "Stage done";
        }
        lives += more;
    } while (showPage(heading) != KEY_BREAK);
    keepScore();
}

void main(void) {
    UCHAR   key;
    static BOOL soundOff;                   // BEEP OFF set in BASIC

    soundOff = IS_SOUND_OFF;
    sdkStartTicks();
    sdkDetectGamepad();
    stage = reached;
    while ((key = showStartPage(stage, best, godMode)) != KEY_BREAK) {
        if (key == KEY_LEFT || key == KEY_4) {
            if (stage) {
                stage--;
            }
        } else if (key == KEY_RIGHT || key == KEY_6) {
            if (stage < (godMode ? STAGES - 1 : reached)) {
                stage++;
            }
        } else if (key == 'S') {
            switchSound();
        } else if (key == 'G') {
            godMode = !godMode;
            if (!godMode && stage > reached) {
                stage = reached;
            }
        } else if (key == KEY_ENTER) {
            play();
        }
    }
    BONOFF(soundOff);
    sdkStopTicks();
    sdkWaitKeyRelease();
    sdkClearScreen();
}
