/*-------------------------------------------------------------------------
;  engine2d layer, building block: objects that appear by a timetable
;  (c) spellbound
;
;    static const Spawn spawns[] = {
;        {.every = 200, .group = SAUCER, .type = &saucerType, .x = DOTS(-8), .spreadY = 15},
;        {0}
;    };
;
;  sdkResetSpawning when a game starts, then sdkSpawnObjects(spawns) in gameUpdate. The table
;  may be another one from frame to frame, e.g. one for each level. State in the SDK.
--------------------------------------------------------------------------*/

#ifndef __sdk_engine2d_spawning_included
#define __sdk_engine2d_spawning_included

#include "engine.h"

typedef struct {
    USHORT16 every;                         // frames, 0 ends the table
    UCHAR   group;
    const ObjectType *type;
    SHORT16 x, y;
    USHORT8 spreadX, spreadY;               // up to so many dots more, random: 0, 1, 3, 7, 15, 31, 63, 127
} Spawn;

void sdkResetSpawning(void);                // the clock of all tables starts, it begins anew after 65536 frames
void sdkSpawnObjects(const Spawn *aSpawns); // once per frame. Without room in its group an object is left out

#endif
