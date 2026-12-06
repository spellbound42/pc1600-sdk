/*-------------------------------------------------------------------------
;  SDK test suite: stub of util/file
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"
#include "../../rom/file/thunks.h"      // fcb and the file calls, to set up a RAM disk

// buf: FCB at 0, path at 128, bytes of sdkReadAvailableBytes at 192
#define IN      ((const CHAR *)(BUF + 128))
#define BYTES   ((ULONG32 *)(BUF + 192))

void call_sdkPathToFcb(void)           { RET_BYTE(sdkPathToFcb(BUF, IN)); }
void call_sdkReadAvailableBytes(void)  { RET_BYTE(sdkReadAvailableBytes(fcb, BYTES)); }

void main(void) {
    agentRun();
}
