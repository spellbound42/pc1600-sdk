/*-------------------------------------------------------------------------
;  SDK test suite: stub of rom/keyboard
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

// buf: data of KBUFSET at 0
void call_KEYGET(void)      { RET_BYTE(KEYGET()); }
void call_KEYGETR(void)     { RET_BYTE(KEYGETR()); }
void call_KEYGETND(void)    { RET_BYTE(KEYGETND()); }
void call_KEYDIRECT(void)   { RET_BYTE(KEYDIRECT()); }
void call_BREAKCHK(void)    { RET_BYTE(BREAKCHK()); }
void call_BREAKRESET(void)  { BREAKRESET(); }
void call_KBUFSET(void)     { KBUFSET(ARG_BYTE(0), BUF); }
void call_CURUDCHK(void)    { RET_BYTE(CURUDCHK()); }
void call_KEYSTRB(void)     { RET_BYTE(KEYSTRB(ARG_BYTE(0))); }
void call_KEYAUX(void)      { RET_BYTE(KEYAUX(ARG_BYTE(0))); }
void call_KEYSTATSET(void)  { KEYSTATSET(ARG_BYTE(0)); }
void call_KEYSTATREAD(void) { RET_BYTE(KEYSTATREAD()); }
void call_OFFCHK(void)      { RET_BYTE(OFFCHK()); }
void call_KEYNORM(void)     { KEYNORM(); }

void main(void) {
    agentRun();
}
