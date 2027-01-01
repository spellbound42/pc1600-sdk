/*-------------------------------------------------------------------------
;  SDK test suite: stub of engine2d/motion
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../game.h"
#include "engine2d/motion.h"

// args: index of the object, heading, amount
void call_sdkAccelerateObject(void) { sdkAccelerateObject(&objects[ARG_BYTE(0)], ARG_BYTE(1), (SHORT8)ARG_BYTE(2)); }
// args: index of the object, friction, rest
void call_sdkApplyFriction(void)    { sdkApplyFriction(&objects[ARG_BYTE(0)], ARG_BYTE(1), ARG_BYTE(2)); }
// args: group
void call_sdkIsGroupAtRest(void)    { RET_BYTE(sdkIsGroupAtRest(ARG_BYTE(0))); }

void main(void) {
    agentRun();
}
