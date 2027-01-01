/*-------------------------------------------------------------------------
;  game layer: tile maps, a world made of cells
;  (c) spellbound
;
;  A map says what is where: wall, door, empty. One byte per cell, the program
;  decides what the values mean. The cells belong to the program, row by row from
;  the top left. The map knows nothing of the screen: the program draws the tiles
;  where it wants them, into a screen buffer or into a scroll ring.
;
;    BYTE cells[MAZE_H][MAZE_W];
;    const TileMap maze = { &cells[0][0], MAZE_W, MAZE_H, TILE_WALL };
;
;    if (sdkReadTile(&maze, x + 1, y) != TILE_WALL) ...
;    SDK_DRAW_TILE(&screen[line][column], pictures[sdkReadTile(&maze, x, y)], TILE_W);
--------------------------------------------------------------------------*/

#ifndef __sdk_game_tilemap_included
#define __sdk_game_tilemap_included

#include <string.h>
#include "../types.h"

typedef struct {
    BYTE    *cells;                 // width * height bytes
    USHORT8 width, height;          // at most 255
    BYTE    outside;                // value of everything outside the map
} TileMap;

// Returns the value of a cell, outside the map aMap->outside. One step to the left of 0 or above it is
// 255, which is always outside: a neighbour cell needs no check before the call.
BYTE sdkReadTile(const TileMap *aMap, USHORT8 aX, USHORT8 aY);

// Sets the value of a cell. Outside the map it does nothing.
void sdkSetTile(const TileMap *aMap, USHORT8 aX, USHORT8 aY, BYTE aTile);

// Draws a tile, 8 dots high, aWidth bytes at aDots, one per dot column, b0 = top dot. aDest is its first
// column in a line of the screen buffer (util/lcd) or in the columns of a scroll ring (game/scrollring).
// Nothing is cut off. In a ring no tile reaches over the end if all begin at a multiple of their width and
// the width divides SCROLL_RING_SIZE: 4, 8, 16.
#define SDK_DRAW_TILE(aDest, aDots, aWidth)     memcpy((aDest), (aDots), (aWidth))

#endif
