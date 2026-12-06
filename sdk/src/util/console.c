/*-------------------------------------------------------------------------
;  util layer: text output, putchar as the basis for <stdio.h>
;  (c) spellbound
--------------------------------------------------------------------------*/

#include <stdio.h>
#include "PC1600.h"

#define LAST_LINE   3
#define NO_CLIP     0xFFFF

#ifdef L_sdkClearScreen
void sdkClearScreen(void) {
    CLS();
    SETANK();
}
#endif


#ifdef L_sdkNewLine
void sdkNewLine(void) {
    USHORT8 y = (USHORT8)CRSRPOS();

    if (y == LAST_LINE) {
        UPSCRL();
        CRSRSET(0, LAST_LINE);
    } else {
        CRSRSET(0, y + 1);
    }
}
#endif



#ifdef L_sdkPrintLine
void sdkPrintLine(USHORT8 aY, const CHAR *aText) {
    ERS1LN(aY);
    CRSRSET(0, aY);
    PRTASTR(STR_TERM, (const BYTE *)aText);
}
#endif


#ifdef L_putchar
// cursor position at which putchar reached the right most column, NO_CLIP if none
static USHORT16 clipPos = NO_CLIP;


int putchar(int c) {
    if (c == '\n') {
        clipPos = NO_CLIP;
        sdkNewLine();
    } else if (clipPos == NO_CLIP || CRSRPOS() != clipPos) {
        clipPos = PRTANK((char)c) ? CRSRPOS() : NO_CLIP;
    }
    return c;
}
#endif
