/*-------------------------------------------------------------------------
;  Level passwords
;  (c) spellbound
;
;  A letter c is stored as code[c - 'A'].
--------------------------------------------------------------------------*/

#include <string.h>
#include "password.h"
#include "levels.h"

static const CHAR code[] = "QWERTYUIOPASDFGHJKLZXCVBNM";

// Encoded passwords of the levels 1, 2, ... (0-based)
static const CHAR passwords[][PASSWORD_MAX + 1] = {
    "TQLN",
    "LZTH",
    "ESODW",
    "VGKKN",
    "ZKOEA",
    "IQKR",
    "ZGXUI",
    "LVTQZ",
    "FTKCT",
    "QUGFN",
    "RKTQR",
    "HQFOE",
    "OFLQF",
    "WGLL",
};

#define PASSWORDS   (sizeof passwords / sizeof passwords[0])


void passwordText(UCHAR aLevel, CHAR *aText) {
    const CHAR  *src = passwords[aLevel - 1];
    UCHAR       n;

    for (; *src; src++) {
        for (n = 0; code[n] != *src; n++) {
        }
        *aText++ = 'A' + n;
    }
    *aText = 0;
}


UCHAR passwordLevel(const CHAR *aText) {
    CHAR    encoded[PASSWORD_MAX + 1];
    CHAR    *dst = encoded;
    UCHAR   n;

    for (n = 0; aText[n]; n++) {
        if (n == PASSWORD_MAX || aText[n] < 'A' || aText[n] > 'Z') {
            return PASSWORD_NONE;
        }
        *dst++ = code[aText[n] - 'A'];
    }
    *dst = 0;
    for (n = 0; n < PASSWORDS && n + 1 < levelCount; n++) {
        if (strcmp(encoded, passwords[n]) == 0) {
            return n + 1;
        }
    }
    return PASSWORD_NONE;
}
