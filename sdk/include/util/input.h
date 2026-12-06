/*-------------------------------------------------------------------------
;  util layer: key input by key state, built on KEYDIRECT
;  (c) spellbound
;
;  For confirmations: a key typed ahead cannot answer, as KEYDIRECT reads the
;  key state and clears the key buffer. No SHIFT, SML or KBII conversion.
;  For typed input use KEYGET. Do not mix both in one dialog.
;  No auto power-off and no timeout while waiting.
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

#endif
