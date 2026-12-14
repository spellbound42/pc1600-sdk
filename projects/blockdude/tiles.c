/*-------------------------------------------------------------------------
;  Tile renderer: grids of 6 x 8 or 4 x 4 tiles in the screen buffer
;  (c) spellbound
--------------------------------------------------------------------------*/

#include <string.h>
#include "tiles.h"

#define TILE_NONE   0xFF        // no tile known in the cell

// One byte per dot column, b0 = top
static const BYTE tiles[][TILE_W] = {
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00},       // empty
    {0xEE, 0xE0, 0xEE, 0xEE, 0x0E, 0xEE},       // wall
    {0xFE, 0x99, 0x81, 0x81, 0x81, 0xFE},       // door
    {0xFF, 0x81, 0x81, 0x81, 0x81, 0xFF},       // block
    {0xAE, 0x93, 0x73, 0x97, 0xAA, 0x02},       // player right
    {0x02, 0xAA, 0x97, 0x73, 0x93, 0xAE},       // player left
};

// Zoom tiles, one nibble per dot column, b0 = top
static const BYTE zoomTiles[][ZOOM_W] = {
    {0x00, 0x00, 0x00, 0x00},                   // empty
    {0x0F, 0x0D, 0x07, 0x0F},                   // wall
    {0x0F, 0x0F, 0x0F, 0x0F},                   // door
    {0x0F, 0x09, 0x09, 0x0F},                   // block
    {0x00, 0x0F, 0x07, 0x0A},                   // player right
    {0x0A, 0x07, 0x0F, 0x00},                   // player left
};

static BYTE     screen[LCD_LINES][LCD_LINE_SIZE];   // the LCD as sdkLoadLcd takes it
static BYTE     dirty;                          // changed lines, b0 = line 0 ... b3 = line 3
static UCHAR    shown[TILES_Y][TILES_X];        // tile in each cell
static UCHAR    shownZoom[LCD_LINES][ZOOM_X];   // upper tile in b7..b4, lower in b3..b0


void tilesReset(void) {
    memset(shown, TILE_NONE, sizeof shown);
    memset(shownZoom, TILE_NONE, sizeof shownZoom);
}


void tilesPut(UCHAR aX, UCHAR aY, UCHAR aTile) {
    const BYTE  *src;
    BYTE        *dst;
    UCHAR       n;

    if (shown[aY][aX] == aTile) {
        return;
    }
    shown[aY][aX] = aTile;
    src = tiles[aTile];
    dst = &screen[aY][aX * TILE_W];
    for (n = TILE_W; n; n--) {
        *dst++ = *src++;
    }
    dirty |= (BYTE)(1 << aY);
}


void tilesPutZoom(UCHAR aX, UCHAR aLine, UCHAR aUpper, UCHAR aLower) {
    const BYTE  *upper, *lower;
    BYTE        *dst;
    UCHAR       pair = (aUpper << 4) | aLower;
    UCHAR       n;

    if (shownZoom[aLine][aX] == pair) {
        return;
    }
    shownZoom[aLine][aX] = pair;
    upper = zoomTiles[aUpper];
    lower = zoomTiles[aLower];
    dst = &screen[aLine][aX * ZOOM_W];
    for (n = ZOOM_W; n; n--) {
        *dst++ = *upper++ | (*lower++ << 4);
    }
    dirty |= (BYTE)(1 << aLine);
}


void tilesFlush(void) {
    sdkLoadLcd(&screen[0][0], dirty);
    dirty = 0;
}
