/*-------------------------------------------------------------------------
;  Game: one level, rules, view and keys
;  (c) spellbound
;
;  The map is a copy of the level in RAM, as blocks move. Coordinates are
;  signed: the view may start left of or above the map.
--------------------------------------------------------------------------*/

#include <string.h>
#include "game.h"
#include "levels.h"
#include "tiles.h"

#define CELL_OUTSIDE    0xFF    // a cell outside the map: wall for the rules, drawn empty

#define DIR_LEFT        (-1)
#define DIR_RIGHT       1

#define LINE_LAST       (TILES_Y - 1)
#define LINE_FALL       (TILES_Y - 2)   // lowest screen line of a falling player
#define SCROLL_LEFT     4       // screen columns that scroll the view, walking outwards
#define SCROLL_RIGHT    (TILES_X - 4)

#define MANUAL_STEP_X   6       // manual scroll steps
#define MANUAL_STEP_Y   1

#define ZOOM_STEP_Y     4       // zoom scroll step

// Ticks until a held stick repeats its step, after the first one and after the others
#define REPEAT_FIRST    20
#define REPEAT_NEXT     10

// The gamepad. A stick and one button, South, are enough to solve a level.
static const GamepadToKey gameButtons[] = {
    {CTL_LEFT, KEY_LEFT},
    {CTL_RIGHT, KEY_RIGHT},
    {CTL_UP, KEY_UP},
    {CTL_DOWN, KEY_DOWN},
    {CTL_SOUTH | CTL_TR, KEY_SPACE},
    {CTL_TL | CTL_EAST, KEY_MODE},
    {CTL_NORTH, KEY_5},
    {CTL_START, KEY_BREAK},
    {0}
};
static const GamepadToKey zoomButtons[] = {
    {CTL_UP, KEY_UP},
    {CTL_DOWN, KEY_DOWN},
    {CTL_TL | CTL_EAST | CTL_START, KEY_MODE},
    {0}
};

static BYTE     map[LEVEL_MAX_BYTES];
static UCHAR    mapWidth;
static UCHAR    mapHeight;
static UCHAR    mapStride;          // bytes per row
static BOOL     scrollsX;           // the occupied columns do not fit into the view
static SHORT8   centreX;            // view of a narrow map: centred on the occupied columns

static SHORT8   playerX;
static SHORT8   playerY;
static SHORT8   playerDir;
static BOOL     carrying;

static SHORT8   viewX;              // map cell in the top left of the screen
static SHORT8   viewY;
static BOOL     doorShown;          // blink phase of the door in the zoom
static SHORT8   zoomLine;           // map line at the top of the zoom


// TRUE: the stick stays in the direction that gives aKey for aTicks ticks from now on.
static BOOL stickHeld(UCHAR aKey, UCHAR aTicks) {
    switch (aKey) {
    case KEY_LEFT:
        return sdkWaitGamepadHeld(CTL_LEFT, aTicks);
    case KEY_RIGHT:
        return sdkWaitGamepadHeld(CTL_RIGHT, aTicks);
    case KEY_UP:
        return sdkWaitGamepadHeld(CTL_UP, aTicks);
    case KEY_DOWN:
        return sdkWaitGamepadHeld(CTL_DOWN, aTicks);
    default:
        return FALSE;
    }
}


static UCHAR cellAt(SHORT8 aX, SHORT8 aY) {
    if ((UCHAR)aX >= mapWidth || (UCHAR)aY >= mapHeight) {
        return CELL_OUTSIDE;
    }
    return (map[(UCHAR)aY * mapStride + ((UCHAR)aX >> 2)] >> (6 - (((UCHAR)aX & 3) << 1))) & 3;
}


static void setCell(SHORT8 aX, SHORT8 aY, UCHAR aCell) {
    BYTE    *cell = &map[(UCHAR)aY * mapStride + ((UCHAR)aX >> 2)];
    UCHAR   shift = 6 - (((UCHAR)aX & 3) << 1);

    *cell = (*cell & ~(3 << shift)) | (aCell << shift);
}


static BOOL passable(SHORT8 aX, SHORT8 aY) {
    UCHAR   cell = cellAt(aX, aY);

    return cell == CELL_EMPTY || cell == CELL_DOOR;
}


static BOOL empty(SHORT8 aX, SHORT8 aY) {
    return cellAt(aX, aY) == CELL_EMPTY;
}


static SHORT8 limit(SHORT8 aValue, SHORT8 aLow, SHORT8 aHigh) {
    if (aValue > aHigh) {
        aValue = aHigh;
    }
    return aValue < aLow ? aLow : aValue;
}


// The tile of map cell (aX, aY) with the player and the carried block on top.
static UCHAR tileAt(SHORT8 aX, SHORT8 aY) {
    UCHAR   cell;

    if (aX == playerX) {
        if (aY == playerY) {
            return playerDir == DIR_RIGHT ? TILE_PLAYER_RIGHT : TILE_PLAYER_LEFT;
        }
        if (carrying && aY == playerY - 1) {
            return TILE_BLOCK;
        }
    }
    cell = cellAt(aX, aY);
    return cell == CELL_OUTSIDE ? TILE_EMPTY : cell;
}


static void draw(void) {
    UCHAR   tx, ty;

    for (ty = 0; ty < TILES_Y; ty++) {
        for (tx = 0; tx < TILES_X; tx++) {
            tilesPut(tx, ty, tileAt(viewX + tx, viewY + ty));
        }
    }
    tilesFlush();
}


// The zoom view with the top map line aTop: the map centred horizontally, the door as doorShown.
static void drawZoom(SHORT8 aTop) {
    SHORT8  left = -(SHORT8)((ZOOM_X - mapWidth) / 2);
    SHORT8  x, y;
    UCHAR   zx, line, upper, lower;

    for (line = 0; line < LCD_LINES; line++) {
        y = aTop + 2 * line;
        x = left;
        for (zx = 0; zx < ZOOM_X; zx++, x++) {
            upper = tileAt(x, y);
            lower = tileAt(x, y + 1);
            if (!doorShown) {
                if (upper == TILE_DOOR) {
                    upper = TILE_EMPTY;
                }
                if (lower == TILE_DOOR) {
                    lower = TILE_EMPTY;
                }
            }
            tilesPutZoom(zx, line, upper, lower);
        }
    }
    tilesFlush();
}


// Top map line of the zoom when it opens: the player in the middle, limited by the map edges.
static SHORT8 zoomTop(void) {
    SHORT8  bottom = mapHeight - ZOOM_Y;

    return limit(playerY - ZOOM_Y / 2, 0, bottom < 0 ? 0 : bottom);
}


// 8 / 2 and the cursor keys up / down move the zoom by ZOOM_STEP_Y lines within the map, then
// it is drawn. FALSE: aKey is no scroll key.
static BOOL zoomScroll(UCHAR aKey) {
    SHORT8  bottom = mapHeight - ZOOM_Y;

    switch (aKey) {
    case KEY_8:
    case KEY_UP:
        zoomLine = limit(zoomLine - ZOOM_STEP_Y, 0, zoomLine);
        break;
    case KEY_2:
    case KEY_DOWN:
        zoomLine = limit(zoomLine + ZOOM_STEP_Y, zoomLine, bottom < 0 ? 0 : bottom);
        break;
    default:
        return FALSE;
    }
    drawZoom(zoomLine);
    return TRUE;
}


// The zoom-out until MODE or BREAK. The door blinks, other keys are ignored.
static void zoom(void) {
    UCHAR   key;

    zoomLine = zoomTop();
    doorShown = TRUE;
    tilesReset();
    drawZoom(zoomLine);
    for (;;) {
        key = sdkWaitInput(NULL, zoomButtons, FALSE, GAME_BLINK_TICKS);
        if (key == KEY_NONE) {
            doorShown = !doorShown;
            drawZoom(zoomLine);
        } else if (key == KEY_MODE || key == KEY_BREAK) {
            tilesReset();
            return;
        } else {
            zoomScroll(key);
        }
    }
}


// The view around the player: the player in screen line 2. A narrow map centred on its occupied
// columns, a wide one with the player as close to the middle as possible.
static void centreView(void) {
    viewY = limit(playerY - 2, 0, mapHeight - TILES_Y);
    viewX = scrollsX ? limit(playerX - TILES_X / 2, 0, mapWidth - TILES_X) : centreX;
}


static void loadLevel(UCHAR aLevel) {
    const Level *level = &levels[aLevel];
    UCHAR       occupied = level->lastColumn - level->firstColumn + 1;

    mapWidth = level->width;
    mapHeight = level->height;
    mapStride = mapWidth >> 2;
    memcpy(map, level->cells, mapStride * mapHeight);

    playerX = level->playerX;
    playerY = level->playerY;
    playerDir = DIR_LEFT;
    carrying = FALSE;

    scrollsX = occupied > TILES_X;
    centreX = level->firstColumn - (TILES_X - occupied) / 2;
    centreView();
}


// After a move of the player by aDx columns, the view follows as a hysteresis: it stays as it is
// as long as the player can be seen. Vertically it moves only as far as needed: the player, and a
// carried block, in the screen; a falling player at most in line LINE_FALL, so the landing can be
// seen. Horizontally, wide maps only: one column per step while the player walks outwards in the
// margin of 4 columns, at least as far as needed to see the player.
static void follow(SHORT8 aDx, BOOL aFalling) {
    SHORT8  line;

    line = playerY - (carrying ? 1 : 0);                // highest line allowed at the top
    if (line < viewY) {
        viewY = line < 0 ? 0 : line;
    }
    line = playerY - (aFalling ? LINE_FALL : LINE_LAST);
    if (line > mapHeight - TILES_Y) {
        line = mapHeight - TILES_Y;
    }
    if (line > viewY) {
        viewY = line;
    }

    if (scrollsX) {
        line = playerX - viewX;                         // screen column
        if (aDx < 0 && line <= SCROLL_LEFT && viewX > 0) {
            viewX--;
        } else if (aDx > 0 && line >= SCROLL_RIGHT && viewX + TILES_X < mapWidth) {
            viewX++;
        }
        if (playerX < viewX) {
            viewX = playerX;
        } else if (playerX > viewX + TILES_X - 1) {
            viewX = playerX - (TILES_X - 1);
        }
    }
}


static void moveTo(SHORT8 aX, SHORT8 aY, BOOL aFalling) {
    SHORT8  dx = aX - playerX;

    playerX = aX;
    playerY = aY;
    follow(dx, aFalling);
}


static void forward(void) {
    SHORT8  x = playerX + playerDir;
    SHORT8  y = playerY;

    if (!passable(x, y)) {
        if (!passable(x, y - 1) || !passable(playerX, playerY - 1)) {
            return;
        }
        y--;                                // climb
    }
    if (carrying && !passable(x, y - 1)) {
        return;
    }
    moveTo(x, y, FALSE);
}


static void leftRight(SHORT8 aDir) {
    if (playerDir == aDir) {
        forward();
    } else {
        playerDir = aDir;
    }
}


static void pickUpPutDown(void) {
    SHORT8  x = playerX + playerDir;
    SHORT8  y = playerY - 1;

    if (!carrying) {
        if (empty(playerX, y) && cellAt(x, playerY) == CELL_BLOCK && empty(x, y)) {
            setCell(x, playerY, CELL_EMPTY);
            carrying = TRUE;
        }
    } else if (empty(x, y)) {
        while (empty(x, y + 1)) {
            y++;
        }
        setCell(x, y, CELL_BLOCK);
        carrying = FALSE;
    }
}


// Moves the view by aDx, aDy within the limits of the manual scroll: one empty column or line
// beyond the map edge. A view already beyond the limit is not pulled back. A map that fits into
// the view horizontally does not scroll horizontally.
static void scrollManual(SHORT8 aDx, SHORT8 aDy) {
    SHORT8  high;

    if (aDx != 0 && !scrollsX) {
        return;
    }
    if (aDx < 0) {
        viewX = limit(viewX + aDx, -1, viewX);
    } else if (aDx > 0) {
        high = mapWidth - (TILES_X - 1);
        if (high < -1) {
            high = -1;
        }
        viewX = limit(viewX + aDx, viewX, high);
    } else if (aDy < 0) {
        viewY = limit(viewY + aDy, -1, viewY);
    } else {
        high = mapHeight - (TILES_Y - 1);
        if (high < -1) {
            high = -1;
        }
        viewY = limit(viewY + aDy, viewY, high);
    }
}


void gamePreview(UCHAR aLevel) {
    loadLevel(aLevel);
    doorShown = TRUE;
    zoomLine = zoomTop();
    drawZoom(zoomLine);
}


void gamePreviewBlink(void) {
    doorShown = !doorShown;
    drawZoom(zoomLine);
}


BOOL gamePreviewKey(UCHAR aKey) {
    return zoomScroll(aKey);
}


UCHAR gamePlay(UCHAR aLevel) {
    UCHAR   key = KEY_NONE;
    UCHAR   wait = REPEAT_FIRST;

    loadLevel(aLevel);
    tilesReset();
    draw();

    while (cellAt(playerX, playerY) != CELL_DOOR) {
        if (passable(playerX, playerY + 1)) {
            moveTo(playerX, playerY + 1, TRUE);     // fall, no key
            draw();
            wait = REPEAT_NEXT;                     // a held stick walks on at its pace
            continue;
        }

        // A held stick repeats its step, a held key does not
        if (stickHeld(key, wait)) {
            wait = REPEAT_NEXT;
        } else {
            wait = REPEAT_FIRST;
            key = sdkWaitInput(NULL, gameButtons, FALSE, WAIT_NO_LIMIT);
        }
        switch (key) {
        case KEY_1:
        case KEY_3:
        case KEY_8:
        case KEY_2:
        case KEY_UP:
        case KEY_DOWN:
            switch (key) {
            case KEY_1:
                scrollManual(-MANUAL_STEP_X, 0);
                break;
            case KEY_3:
                scrollManual(MANUAL_STEP_X, 0);
                break;
            case KEY_2:
            case KEY_DOWN:
                scrollManual(0, MANUAL_STEP_Y);
                break;
            default:
                scrollManual(0, -MANUAL_STEP_Y);
                break;
            }
            draw();
            continue;
        }

        switch (key) {
        case KEY_4:
        case KEY_LEFT:
            leftRight(DIR_LEFT);
            break;
        case KEY_6:
        case KEY_RIGHT:
            leftRight(DIR_RIGHT);
            break;
        case KEY_SPACE:
            pickUpPutDown();
            follow(0, FALSE);               // a block picked up in line 0 must be seen
            break;
        case KEY_5:
            centreView();
            break;
        case KEY_MODE:
            zoom();
            break;
        case KEY_BREAK:
            return GAME_GIVE_UP;
        }
        draw();
    }
    return GAME_DONE;
}
