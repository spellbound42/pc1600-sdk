/*-------------------------------------------------------------------------
;  The levels: what the rover meets between two stations
;  (c) spellbound
;
;  A level is a list of events in the order of the way. Each has the free
;  ground in front of it, in steps of 4 dots, and what comes then.
--------------------------------------------------------------------------*/

#ifndef __levels_included
#define __levels_included

#include "PC1600.h"

// Kind in b7, b6, the width (crater, rock) or the kind of the drifter in b5-b0
#define EVENT_KIND      0xC0
#define EVENT_VALUE     0x3F
#define EVENT_STATION   0x00        // the end of the level
#define EVENT_CRATER    0x40
#define EVENT_ROCK      0x80
#define EVENT_HARD      0x01        // added to the width of a rock, which is even: it has a hard core
#define EVENT_DRIFTER   0xC0        // appears at the edge of the screen, takes no ground

#define DRIFTER_SAUCER  0
#define DRIFTER_CRAB    1
#define DRIFTER_HUNTER  2
#define DRIFTER_MINER   3           // needs 180 dots of free ground behind it

typedef struct {
    UCHAR   gap;                    // free ground in front, 4 dots each
    UCHAR   what;                   // EVENT_...
} Event;

typedef struct {
    const CHAR  *name;              // up to 20 characters
    const Event *events;
    BOOL        solid;              // the ground is filled
    UCHAR       drifters;           // at most at the same time, up to 3
} Level;

extern const Level levels[];
extern const UCHAR levelCount;

#endif
