/*-------------------------------------------------------------------------
;  SDK test suite: stub of engine2d/spawning
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../game.h"
#include "engine2d/spawning.h"

Spawn spawns[2][4];                         // two tables, set by the test

void call_sdkResetSpawning(void)  { sdkResetSpawning(); }
// args: number of the table, frames
void call_sdkSpawnObjects(void) {
    USHORT16 n;

    for (n = ARG_WORD(1); n; n--) {
        sdkSpawnObjects(spawns[ARG_BYTE(0)]);
    }
}
void call_sdkSetRandomSeed(void)  { sdkSetRandomSeed(ARG_WORD(0)); }

void main(void) {
    agentRun();
}
