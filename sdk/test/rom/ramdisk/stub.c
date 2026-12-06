/*-------------------------------------------------------------------------
;  SDK test suite: stub of rom/ramdisk
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"
#include "../file/thunks.h"         // to look at the RAM disk

// buf: format row of SET_ID at 0
void call_WPCHK(void)    { RET_BYTE(WPCHK(ARG_BYTE(0))); }
void call_SET_ID(void)   { SET_ID(ARG_BYTE(0), BUF); }
void call_INITMDSK(void) { RET_BYTE(INITMDSK(ARG_BYTE(0), ARG_BYTE(1))); }

void main(void) {
    agentRun();
}
