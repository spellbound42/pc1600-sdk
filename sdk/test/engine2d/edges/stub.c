/*-------------------------------------------------------------------------
;  SDK test suite: stub of engine2d/edges
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../game.h"
#include "engine2d/edges.h"

// args: index of the object
void call_sdkWrapObject(void)     { sdkWrapObject(&objects[ARG_BYTE(0)]); }

void main(void) {
    agentRun();
}
