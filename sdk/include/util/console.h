/*-------------------------------------------------------------------------
;  util layer: text output, putchar as the basis for <stdio.h>
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __pc1600_util_console_included
#define __pc1600_util_console_included

#include "../types.h"

// Clears the screen, character mode, cursor to (0,0).
void sdkClearScreen(void);

// Cursor to the start of the next line, scrolls in the last line.
void sdkNewLine(void);

// Clears line aY (0-3) and prints aText there from column 0, up to &00. Normal matrix only.
// The right most column ends the text as in PRTASTR. Cursor behind the text.
void sdkPrintLine(USHORT8 aY, const CHAR *aText);

// putchar, declared in <stdio.h>: '\n' as sdkNewLine, every other character by PRTANK.
// The right most column ends the line as in PRTASTR: further characters are not shown
// until '\n' or a new cursor position. Not reentrant.

#endif
