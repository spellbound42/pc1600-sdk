/*-------------------------------------------------------------------------
;  SDK test suite: the game of the engine2d stubs, set up by objects.py
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../agent/agent.h"
#include "engine2d/engine.h"

// The groups lie in one array with an unused object before and behind each. Mirrored in objects.py
Object objects[17];
const Group gameGroups[] = {
    {&objects[1], 4},
    {&objects[6], 7},
    {&objects[14], 2},
    {NULL, 0}
};

ObjectType types[8];                        // set by the test

// args: group, index of the type, x, y
void call_sdkAddObject(void) {
    RET_PTR(sdkAddObject(ARG_BYTE(0), &types[ARG_BYTE(1)], (SHORT16)ARG_WORD(2), (SHORT16)ARG_WORD(4)));
}
void call_sdkResetEngine2D(void) { sdkResetEngine2D(); }
void call_sizes(void) {
    BUF[0] = sizeof(Object);
    BUF[1] = sizeof(ObjectType);
}
