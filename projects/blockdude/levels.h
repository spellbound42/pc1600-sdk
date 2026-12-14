/*-------------------------------------------------------------------------
;  Levels, packed from the files in levels/ by packlevels.py at build time
;  (c) spellbound
;
;  Cells: 2 bits each, 4 per byte, first cell in b7..b6, rows from the top.
--------------------------------------------------------------------------*/

#ifndef __levels_included
#define __levels_included

#include "PC1600.h"

#define CELL_EMPTY      0
#define CELL_WALL       1
#define CELL_DOOR       2
#define CELL_BLOCK      3

#define LEVEL_MAX_BYTES 152     // cell bytes of the largest map, 32 x 19

typedef struct {
    UCHAR       width;          // cells, a multiple of 4
    UCHAR       height;
    UCHAR       playerX;        // player start
    UCHAR       playerY;
    UCHAR       firstColumn;    // occupied columns: wall, block or door
    UCHAR       lastColumn;
    const BYTE  *cells;         // width / 4 * height bytes
} Level;

extern const Level  levels[];
extern const UCHAR  levelCount;

#endif
