/*-------------------------------------------------------------------------
;  SDK test suite: stub of rom/memory
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

void call_BANKREAD(void) { RET_BYTE(BANKREAD(ARG_BYTE(0))); }

// ret[0] = result, ret[1] = BANKREAD of the page afterwards, ret[2] = port &31 afterwards.
// The old bank is restored before returning to the agent.
void call_BANKSET(void) {
    USHORT8 page = ARG_BYTE(0);
    USHORT8 old = BANKREAD(page);

    cb.ret[0] = BANKSET(page, ARG_BYTE(1));
    cb.ret[1] = BANKREAD(page);
    cb.ret[2] = PORT_MAP;
    BANKSET(page, old);
}

void call_MEMORYCHK(void) { RET_BYTE(MEMORYCHK(ARG_BYTE(0), ARG_BYTE(1))); }
void call_SSLOTMP(void)   { SSLOTMP(); }
void call_SETPRSLOT(void) { SETPRSLOT(); }
void call_SLOT1MAP(void)  { SLOT1MAP(ARG_BYTE(0)); }
void call_SLOT2MAP(void)  { SLOT2MAP(ARG_BYTE(0)); }
void call_EXROMWK(void)   { EXROMWK(ARG_BYTE(0), ARG_WORD(1)); }

void main(void) {
    agentRun();
}
