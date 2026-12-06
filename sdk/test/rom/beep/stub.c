/*-------------------------------------------------------------------------
;  SDK test suite: stub of rom/beep
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

void call_BOUT(void)   { RET_BYTE(BOUT(ARG_BYTE(0), ARG_WORD(1), ARG_WORD(3))); }
void call_SOUT(void)   { RET_BYTE(SOUT(ARG_BYTE(0), ARG_WORD(1))); }
void call_SWAIT(void)  { RET_BYTE(SWAIT(ARG_WORD(0))); }
void call_BONOFF(void) { BONOFF(ARG_BYTE(0)); }
void call_BON(void)    { BON(); }
void call_BUZON(void)  { BUZON(); }

void main(void) {
    agentRun();
}
