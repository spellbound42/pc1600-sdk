/*-------------------------------------------------------------------------
;  SDK test suite: stub of util/system
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

void call_sdkIsDirectMode(void)    { RET_BYTE(sdkIsDirectMode()); }
// buf: the start at 0
void call_sdkReadAvailableRAM(void) { RET_WORD(sdkReadAvailableRAM((BYTE **)BUF)); }

void main(void) {
    agentRun();
}
