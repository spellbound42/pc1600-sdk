/*-------------------------------------------------------------------------
;  SDK test suite: stub of util/timer
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

// sdkTicks is read by its address
void call_sdkStartTicks(void) { sdkStartTicks(); }
void call_sdkStopTicks(void)  { sdkStopTicks(); }

void call_sdkStartFrame(void)     { sdkStartFrame(); }
void call_sdkReadFrameTicks(void) { RET_BYTE(sdkReadFrameTicks()); }

// args[0]: page, args[1]: bank
void call_sdkSelectBank(void)     { RET_BYTE(sdkSelectBank(ARG_BYTE(0), ARG_BYTE(1))); }

void main(void) {
    agentRun();
}
