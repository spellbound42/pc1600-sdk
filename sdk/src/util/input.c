/*-------------------------------------------------------------------------
;  util layer: key input by key state, built on KEYDIRECT
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"

// TRUE: no key was down at the last look of a function of this module, so the next key down is
// new. Shared by all functions of the module, so they can be mixed. Starts FALSE: a key held at
// the start of the program, such as ENTER of the CALL, is not new.
extern BOOL pc1600_keyReleased;


#ifdef L_pc1600_keyReleased
BOOL pc1600_keyReleased;
#endif


#ifdef L_sdkWaitKeyRelease
void sdkWaitKeyRelease(void) {
    while (KEYDIRECT() != KEY_NONE) {
    }
    pc1600_keyReleased = TRUE;
    if (BREAKCHK()) {
        BREAKRESET();
    }
}
#endif


#ifdef L_sdkWaitKeyPress
static BOOL isIn(UCHAR aKey, const UCHAR *aKeys) {
    for (; *aKeys != KEY_NONE; aKeys++) {
        if (*aKeys == aKey) {
            return TRUE;
        }
    }
    return FALSE;
}


UCHAR sdkWaitKeyPress(const UCHAR *aKeys) {
    UCHAR key;

    sdkWaitKeyRelease();
    for (;;) {
        key = KEYDIRECT();
        if (key != KEY_NONE && (aKeys == NULL || isIn(key, aKeys))) {
            pc1600_keyReleased = FALSE;
            return key;
        }
    }
}
#endif


#ifdef L_sdkAskYesNo
static const UCHAR yesNoKeys[] = { 'Y', 'N', KEY_BREAK, KEY_NONE };


UCHAR sdkAskYesNo(void) {
    switch (sdkWaitKeyPress(yesNoKeys)) {
    case 'Y':
        return ANSWER_YES;
    case 'N':
        return ANSWER_NO;
    default:
        return ANSWER_BREAK;
    }
}
#endif


#ifdef L_sdkGetKeyDown
UCHAR sdkGetKeyDown(void) {
    UCHAR key = KEYDIRECT();

    if (key == KEY_NONE) {
        pc1600_keyReleased = TRUE;
    } else if (pc1600_keyReleased) {
        pc1600_keyReleased = FALSE;
        return key;
    }
    return KEY_NONE;
}
#endif


#ifdef L_sdkWaitKeyDown
UCHAR sdkWaitKeyDown(UCHAR aTicks) {
    UCHAR start = sdkTicks;
    UCHAR key;

    do {
        key = sdkGetKeyDown();
        if (key != KEY_NONE) {
            return key;
        }
    } while ((UCHAR)(sdkTicks - start) < aTicks);
    return KEY_NONE;
}
#endif
