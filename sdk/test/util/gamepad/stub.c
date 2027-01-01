/*-------------------------------------------------------------------------
;  SDK test suite: stub of util/gamepad
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

// buf: the GamepadState at 0
void call_sdkDetectGamepad(void) { RET_BYTE(sdkDetectGamepad()); }
void call_sdkReadGamepad(void)   { sdkReadGamepad((GamepadState *)BUF); }

void main(void) {
    agentRun();
}
