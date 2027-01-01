/*-------------------------------------------------------------------------
;  game layer: sprites, small pictures at any position of the screen
;  (c) spellbound
;
;  The screen is a buffer of the caller as for sdkLoadLcd (util/lcd): LCD_LINES
;  lines of LCD_LINE_SIZE bytes, one byte per dot column, b0 = top dot. A program
;  draws its background, then the sprites, and loads the buffer to the LCD.
;  Nothing below a sprite is saved.
;
;  Two kinds, each in two sizes:
;    sprite          adds its dots, the background shines through
;    masked sprite   clears what its mask covers first
;    strip           8 dots high, a byte per column
;    large           several strips one below the other: 16, 24 or 32 dots high
;
;  aX, aY is the top left dot. It may lie outside the screen, a sprite is cut off
;  on all four sides. A width of 0 draws nothing.
;  The drawing functions keep their state in the SDK, they are not reentrant.
--------------------------------------------------------------------------*/

#ifndef __sdk_game_sprite_included
#define __sdk_game_sprite_included

#include "../types.h"

// Column of a masked sprite, b0 = top dot
typedef struct {
    BYTE dots;
    BYTE mask;                      // what the column covers, its own dots included
} MaskedSpriteColumn;

// Draws a strip of aWidth columns into aScreen.
void sdkDrawSprite(BYTE *aScreen, const BYTE *aDots, USHORT8 aWidth, SHORT16 aX, SHORT8 aY);
void sdkDrawMaskedSprite(BYTE *aScreen, const MaskedSpriteColumn *aColumns, USHORT8 aWidth, SHORT16 aX, SHORT8 aY);

// Draws aStrips strips one below the other. The data has all columns of the top strip first, then
// those of the next one.
void sdkDrawLargeSprite(BYTE *aScreen, const BYTE *aDots, USHORT8 aWidth, SHORT16 aX, SHORT8 aY, USHORT8 aStrips);
void sdkDrawLargeMaskedSprite(BYTE *aScreen, const MaskedSpriteColumn *aColumns, USHORT8 aWidth, SHORT16 aX, SHORT8 aY,
                              USHORT8 aStrips);

// A rectangle of dots, x, y is its top left dot. Width and height are at least 1.
typedef struct {
    SHORT16 x;
    SHORT8  y;
    USHORT8 width, height;
} BoundingBox;

// TRUE: the boxes have at least one dot in common. Side by side is no overlap. The program chooses
// the boxes: smaller than the sprite, and a graze does not count.
BOOL sdkIsBoxOverlapping(const BoundingBox *aBox1, const BoundingBox *aBox2);

#endif
