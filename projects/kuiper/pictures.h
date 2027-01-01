/*-------------------------------------------------------------------------
;  KUIPER BELT: the pictures, generated from sprites.txt and title.txt
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __pictures_included
#define __pictures_included

#include "PC1600.h"

// One byte per dot column, b0 = top, several pictures one after the other
extern const BYTE shipDots[];               // 32 headings
extern const BYTE flameDots[];              // 16 headings long, 16 short
extern const BYTE bigDots[], midDots[], smallDots[];
extern const BYTE iceDots[], splinterDots[];
extern const BYTE ironDots[];               // whole, after one hit, after two
extern const BYTE saucerDots[], hunterDots[], shotDots[];
extern const BYTE burstDots[];              // 3 pictures
extern const BYTE digitDots[];              // 0 to 9, 3 columns each

// Comes with the title picture in it, which the first page draws over.
extern BYTE screen[LCD_LINES][LCD_LINE_SIZE];

#endif
