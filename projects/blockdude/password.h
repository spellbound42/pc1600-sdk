/*-------------------------------------------------------------------------
;  Level passwords
;  (c) spellbound
;
;  Every level but the first has a password of 4 or 5 letters A-Z. The code
;  holds them encoded by a fixed permutation of the alphabet only.
--------------------------------------------------------------------------*/

#ifndef __password_included
#define __password_included

#include "PC1600.h"

#define PASSWORD_MAX    5           // letters
#define PASSWORD_NONE   0xFF        // passwordLevel: no level

// The password of level aLevel (1 ... levelCount - 1, 0-based) to aText, ended by 0.
void passwordText(UCHAR aLevel, CHAR *aText);

// The level (0-based) of password aText, ended by 0, or PASSWORD_NONE.
UCHAR passwordLevel(const CHAR *aText);

#endif
