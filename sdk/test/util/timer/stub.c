/*-------------------------------------------------------------------------
;  SDK test suite: stub of util/timer
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

// sdkTicks is read by its address
void call_sdkStartTicks(void) { sdkStartTicks(); }
void call_sdkStopTicks(void)  { sdkStopTicks(); }

void main(void) {
    agentRun();
}
