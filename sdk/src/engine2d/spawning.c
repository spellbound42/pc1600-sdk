/*-------------------------------------------------------------------------
;  engine2d layer, building block: objects that appear by a timetable
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"
#include "engine2d/spawning.h"

// Frames since sdkResetSpawning, shared by both functions
extern USHORT16 _sdkSpawnFrames;


#ifdef L__sdkSpawnFrames
USHORT16 _sdkSpawnFrames;
#endif


#ifdef L_sdkResetSpawning
void sdkResetSpawning(void) {
    _sdkSpawnFrames = 0;
}
#endif


#ifdef L_sdkSpawnObjects
static SHORT16 spread(SHORT16 aStart, USHORT8 aDots) {
    return aDots ? aStart + ((SHORT16)(sdkRandomByte() & aDots) << 8) : aStart;
}

void sdkSpawnObjects(const Spawn *aSpawns) {
    SHORT16 x;

    _sdkSpawnFrames++;
    for (; aSpawns->every; aSpawns++) {
        if (_sdkSpawnFrames % aSpawns->every == 0) {
            x = spread(aSpawns->x, aSpawns->spreadX);
            sdkAddObject(aSpawns->group, aSpawns->type, x, spread(aSpawns->y, aSpawns->spreadY));
        }
    }
}
#endif
