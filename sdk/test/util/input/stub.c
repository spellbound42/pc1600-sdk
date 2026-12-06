/*-------------------------------------------------------------------------
;  SDK test suite: stub of util/input
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

// args[0] = 1: the keys of sdkWaitKeyPress in buf, 0 = NULL
void call_sdkWaitKeyRelease(void) { sdkWaitKeyRelease(); }
void call_sdkWaitKeyPress(void)   { RET_BYTE(sdkWaitKeyPress(ARG_BYTE(0) ? BUF : NULL)); }
void call_sdkAskYesNo(void)       { RET_BYTE(sdkAskYesNo()); }

// setup and checks; buf: codes for KBUFSET
void call_BREAKCHK(void)          { RET_BYTE(BREAKCHK()); }
void call_KBUFSET(void)           { KBUFSET(ARG_BYTE(0), BUF); }
void call_KEYGETR(void)           { RET_BYTE(KEYGETR()); }

void main(void) {
    agentRun();
}
