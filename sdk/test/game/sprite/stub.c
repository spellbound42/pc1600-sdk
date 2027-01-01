/*-------------------------------------------------------------------------
;  SDK test suite: stub of game/sprite
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

// The screen with a line before and behind it, found by its address: nothing may be drawn there
struct {
    BYTE before[LCD_LINE_SIZE];
    BYTE lines[LCD_LINES][LCD_LINE_SIZE];
    BYTE behind[LCD_LINE_SIZE];
} screen;

BYTE sprite[512];                          // dots, or dots and mask of each column

#define SCREEN      (&screen.lines[0][0])
#define COLUMNS     ((const MaskedSpriteColumn *)sprite)

// args: x (2 bytes), y, width, strips
#define X           ((SHORT16)ARG_WORD(0))
#define Y           ((SHORT8)ARG_BYTE(2))
#define WIDTH       ARG_BYTE(3)
#define STRIPS      ARG_BYTE(4)

void call_sdkDrawSprite(void)            { sdkDrawSprite(SCREEN, sprite, WIDTH, X, Y); }
void call_sdkDrawMaskedSprite(void)      { sdkDrawMaskedSprite(SCREEN, COLUMNS, WIDTH, X, Y); }
void call_sdkDrawLargeSprite(void)       { sdkDrawLargeSprite(SCREEN, sprite, WIDTH, X, Y, STRIPS); }
void call_sdkDrawLargeMaskedSprite(void) { sdkDrawLargeMaskedSprite(SCREEN, COLUMNS, WIDTH, X, Y, STRIPS); }

// buf: two boxes, 5 bytes each
void call_sdkIsBoxOverlapping(void) {
    RET_BYTE(sdkIsBoxOverlapping((const BoundingBox *)BUF, (const BoundingBox *)(BUF + sizeof(BoundingBox))));
}

void main(void) {
    agentRun();
}
