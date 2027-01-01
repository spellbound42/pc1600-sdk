/*-------------------------------------------------------------------------
;  game layer: scroll rings, a background that scrolls sideways
;  (c) spellbound
;
;  A ring holds one text line of a world, SCROLL_RING_SIZE dot columns, one byte
;  each, b0 = top dot. LCD_LINE_SIZE of them are visible, from the column first on.
;  Nothing is moved to scroll: the program adds to first, which wraps by itself,
;  and writes new columns ahead of the edge before they come into view.
;
;    ground.first += 4;
;    sdkDrawScrollRing(screen, &ground);
;    sdkDrawSprite(screen, rover, ROVER_W, x, y);
;    if (sdkIsSpriteHittingRing(&ground, rover, ROVER_W, x, y)) ...
;    if (ground.columns[SCROLL_RING_INDEX(ground, x + 3)] & 0x80) ...
;
;  A world of several lines has a ring for each. They may move at different
;  speeds, which gives depth.
--------------------------------------------------------------------------*/

#ifndef __sdk_game_scrollring_included
#define __sdk_game_scrollring_included

#include "../types.h"

#define SCROLL_RING_SIZE    256

typedef struct {
    BYTE    columns[SCROLL_RING_SIZE];
    UCHAR   first;                  // column at the left edge of the screen
    USHORT8 line;                   // text line of the screen, 0-3, not checked
} ScrollRing;

// Index in columns of the column at the screen position aX. aX may lie outside the screen, such as
// LCD_LINE_SIZE for the next column to come into view.
#define SCROLL_RING_INDEX(aRing, aX)    ((UCHAR)((aRing).first + (aX)))

// Copies the visible columns into the line of the ring in aScreen, a buffer as for sdkLoadLcd (util/lcd).
// Replaces what the line held.
void sdkDrawScrollRing(BYTE *aScreen, const ScrollRing *aRing);

// Pixel-perfect test: TRUE if a dot of the sprite meets a dot of the ring. The parameters are those of
// sdkDrawSprite (game/sprite), a strip 8 dots high. What is cut off at the edges of the screen does not
// count. A strip between two lines needs a call for each ring, a large sprite one for each strip.
// Keeps its state in the SDK, not reentrant.
BOOL sdkIsSpriteHittingRing(const ScrollRing *aRing, const BYTE *aDots, USHORT8 aWidth, SHORT16 aX, SHORT8 aY);

#endif
