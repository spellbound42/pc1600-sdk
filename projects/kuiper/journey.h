/*-------------------------------------------------------------------------
;  KUIPER BELT: the journey, stage by stage
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __journey_included
#define __journey_included

#include "PC1600.h"

#define STAGES      5
#define WAVES       3                       // of a stage

// A wave: how many asteroids of each kind, and which enemies come
enum { STONES, ICES, IRONS, KINDS, ENEMIES = KINDS, WAVE_SIZE };

enum { NONE, SAUCERS, HUNTERS, BOTH };      // ENEMIES

typedef struct {
    const CHAR *name;                       // of the place
    UCHAR   distance;                       // from the sun in AU, 2 digits
    SHORT8  speed;                          // of new asteroids, as sdkAccelerateObject: 8 = half a dot per frame
    UCHAR   waves[WAVES][WAVE_SIZE];        // There is room for 12 asteroids: a stone and an ice take 4 with their
                                            // pieces, an iron 1
} Stage;

extern const Stage stages[STAGES];

#endif
