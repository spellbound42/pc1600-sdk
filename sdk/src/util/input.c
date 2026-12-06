/*-------------------------------------------------------------------------
;  util layer: key input by key state, built on KEYDIRECT
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"


#ifdef L_sdkWaitKeyRelease
void sdkWaitKeyRelease(void) {
    while (KEYDIRECT() != KEY_NONE) {
    }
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
