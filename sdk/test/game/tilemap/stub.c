/*-------------------------------------------------------------------------
;  SDK test suite: stub of game/tilemap
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

TileMap map;                                // set by the test
BYTE cells[1280];                           // cells of the map with bytes around them

// the two targets of a tile
BYTE screen[LCD_LINES][LCD_LINE_SIZE];

// args: x, y, tile
void call_sdkReadTile(void)     { RET_BYTE(sdkReadTile(&map, ARG_BYTE(0), ARG_BYTE(1))); }
void call_sdkSetTile(void)      { sdkSetTile(&map, ARG_BYTE(0), ARG_BYTE(1), ARG_BYTE(2)); }

// args: line, column, width. buf: the picture of the tile. In cells: the columns of a ring
void call_SDK_DRAW_TILE(void)   { SDK_DRAW_TILE(&screen[ARG_BYTE(0)][ARG_BYTE(1)], BUF, ARG_BYTE(2)); }
void call_drawToRing(void)      { SDK_DRAW_TILE(&((ScrollRing *)cells)->columns[ARG_BYTE(1)], BUF, ARG_BYTE(2)); }

void main(void) {
    agentRun();
}
