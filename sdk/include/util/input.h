/*-------------------------------------------------------------------------
;  util layer: key input by key state, built on KEYDIRECT
;  (c) spellbound
;
;  For confirmations: a key typed ahead cannot answer, as KEYDIRECT reads the
;  key state and clears the key buffer. No SHIFT, SML or KBII conversion.
;  For typed input use KEYGET. Do not mix both in one dialog.
;  No auto power-off and no timeout while waiting.
;
;  For games: KEYDIRECT tells which key is held, sdkGetKeyDown and
;  sdkWaitKeyDown which key went down. All functions of this module share one
;  state, whether all keys were up since the last key they returned, so they
;  can be mixed: a key counts once, whichever function returned it.
;
;  BREAK: KEYDIRECT gives KEY_BREAK only for BREAK alone. BREAK together with
;  another key gives KEY_NONE. BREAK also sets a latch (b1 of port &1B) on the
;  press edge, which stays set after the release. sdkWaitKeyRelease clears it
;  with BREAKRESET, which also clears the OFF flag (b0 of &F07C).
--------------------------------------------------------------------------*/

#ifndef __pc1600_util_input_included
#define __pc1600_util_input_included

#include <stddef.h>
#include "../types.h"

// Results of sdkAskYesNo
#define ANSWER_NO       0       // N
#define ANSWER_YES      1       // Y
#define ANSWER_BREAK    2       // BREAK

// Waits until no key is down, then leaves the keyboard at rest: key buffer empty, BREAK latch
// clear. Clearing the latch also clears the OFF flag (BREAKRESET).
void sdkWaitKeyRelease(void);

// Waits for a key of aKeys to be pressed, returns its key code while the key is still down.
// aKeys: key codes, KEY_NONE ends the list, KEY_BREAK allowed. NULL = any key. Ignores other keys.
// Waits for the release first, so ENTER of the CALL and a key held from before do not count.
// No repeat: a held key counts once. Call sdkWaitKeyRelease before returning to BASIC or
// using KEYGET, so that the key and the BREAK latch do not reach them.
UCHAR sdkWaitKeyPress(const UCHAR *aKeys);

// ANSWER_YES, ANSWER_NO or ANSWER_BREAK on key down, as sdkWaitKeyPress. Ignores all other keys.
// The caller decides what BREAK means: abort, N, or ask again.
UCHAR sdkAskYesNo(void);

// A key that went down: its key code while it is down, KEY_NONE if there is none. Does not wait.
// A key counts once, and only after all keys were up: a held key and a key held from before the
// start of the program give KEY_NONE. Unlike sdkWaitKeyPress, a key pressed after all keys were
// up counts even if it went down before the call. Call sdkWaitKeyRelease before returning to BASIC
// or using KEYGET, as for sdkWaitKeyPress.
UCHAR sdkGetKeyDown(void);

// Waits for a key that goes down, as sdkGetKeyDown, but at most aTicks ticks (sdkTicks), 0 = one
// look. Result: the key code while the key is down, KEY_NONE after the time. Needs sdkStartTicks.
UCHAR sdkWaitKeyDown(UCHAR aTicks);

#endif
