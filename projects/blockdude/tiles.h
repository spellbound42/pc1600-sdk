/*-------------------------------------------------------------------------
;  Tile renderer: grids of 6 x 8 or 4 x 4 tiles in the screen buffer
;  (c) spellbound
;
;  Normal: one tile per character cell, 26 x 4. Zoom: 4 x 4 tiles, 39 x 8,
;  two tile rows per text line. The renderer remembers the tiles of each cell
;  and only writes cells that change. The screen buffer holds the LCD lines as
;  sdkLoadLcd takes them; tilesFlush writes the changed lines.
--------------------------------------------------------------------------*/

#ifndef __tiles_included
#define __tiles_included

#include "PC1600.h"

#define TILE_W          6
#define TILES_X         (LCD_LINE_SIZE / TILE_W)
#define TILES_Y         LCD_LINES
#define ZOOM_W          4
#define ZOOM_X          (LCD_LINE_SIZE / ZOOM_W)
#define ZOOM_Y          (2 * LCD_LINES)

// Tiles, the first four equal the cell codes of the levels
#define TILE_EMPTY          0
#define TILE_WALL           1
#define TILE_DOOR           2
#define TILE_BLOCK          3
#define TILE_PLAYER_RIGHT   4
#define TILE_PLAYER_LEFT    5

// Forgets the tiles on the screen: the next tilesPut or tilesPutZoom writes every cell. Call it
// when the screen buffer was changed by other means, and when changing between normal and zoom.
void tilesReset(void);

// Puts aTile into cell (aX, aY) of the screen buffer and marks the line, if it changes.
void tilesPut(UCHAR aX, UCHAR aY, UCHAR aTile);

// Puts the zoom tiles aUpper and aLower into the zoom cells (aX, 2 * aLine) and (aX, 2 * aLine + 1)
// of the screen buffer and marks the line, if they change.
void tilesPutZoom(UCHAR aX, UCHAR aLine, UCHAR aUpper, UCHAR aLower);

// Writes the lines of the screen buffer that changed to the LCD.
void tilesFlush(void);

#endif
