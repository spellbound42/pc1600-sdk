/*-------------------------------------------------------------------------
;  Game: one level, rules, view and keys
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __game_included
#define __game_included

#include "PC1600.h"

#define GAME_DONE       0       // the player reached the door
#define GAME_GIVE_UP    1       // BREAK

#define GAME_BLINK_TICKS    26  // blink phase of the door in the zoom and the preview, about 400 ms

// Draws level aLevel (0-based) from its start in the zoom tiles, the view the zoom-out opens with,
// the door shown. The left 12 dots stay empty.
void gamePreview(UCHAR aLevel);

// Changes the blink phase of the door in the preview and draws it.
void gamePreviewBlink(void);

// Scrolls the preview as in the zoom-out (8 / 2, cursor up / down) and draws it. FALSE: aKey is no
// scroll key, nothing changed.
BOOL gamePreviewKey(UCHAR aKey);

// Plays level aLevel (0-based) until the door is reached or the player gives up. GAME_...
UCHAR gamePlay(UCHAR aLevel);

#endif
