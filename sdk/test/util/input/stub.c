/*-------------------------------------------------------------------------
;  SDK test suite: stub of util/input
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

// args[0] = 1: the keys of sdkWaitKeyPress in buf, 0 = NULL
void call_sdkWaitKeyRelease(void) { sdkWaitKeyRelease(); }
void call_sdkWaitKeyPress(void)   { RET_BYTE(sdkWaitKeyPress(ARG_BYTE(0) ? BUF : NULL)); }
void call_sdkAskYesNo(void)       { RET_BYTE(sdkAskYesNo()); }
void call_sdkGetKeyDown(void)     { RET_BYTE(sdkGetKeyDown()); }
void call_sdkWaitKeyDown(void)    { RET_BYTE(sdkWaitKeyDown(ARG_BYTE(0))); }
void call_sdkStartTicks(void)     { sdkStartTicks(); }

// setup and checks; buf: codes for KBUFSET
void call_BREAKCHK(void)          { RET_BYTE(BREAKCHK()); }
void call_KBUFSET(void)           { KBUFSET(ARG_BYTE(0), BUF); }
void call_KEYGETR(void)           { RET_BYTE(KEYGETR()); }

void main(void) {
    agentRun();
}
