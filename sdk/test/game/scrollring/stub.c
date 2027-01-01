/*-------------------------------------------------------------------------
;  SDK test suite: stub of game/scrollring
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

// The screen with a line before and behind it, found by its address: nothing may be drawn there
struct {
    BYTE before[LCD_LINE_SIZE];
    BYTE lines[LCD_LINES][LCD_LINE_SIZE];
    BYTE behind[LCD_LINE_SIZE];
} screen;

// The ring with a byte before and behind its columns that must not be read as a column
struct {
    BYTE       before;
    ScrollRing ring;
} world;

void call_sdkDrawScrollRing(void) { sdkDrawScrollRing(&screen.lines[0][0], &world.ring); }

// args: x (2 bytes), y, width. buf: the dots of the sprite
void call_sdkIsSpriteHittingRing(void) {
    RET_BYTE(sdkIsSpriteHittingRing(&world.ring, BUF, ARG_BYTE(3), (SHORT16)ARG_WORD(0), (SHORT8)ARG_BYTE(2)));
}

void call_SCROLL_RING_INDEX(void) { RET_WORD(SCROLL_RING_INDEX(world.ring, (SHORT16)ARG_WORD(0))); }

void main(void) {
    agentRun();
}
