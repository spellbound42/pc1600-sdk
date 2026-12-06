/*-------------------------------------------------------------------------
;  SDK test suite: stub of rom/bankcall
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

#define F07D (*(volatile BYTE *)CD_MIRROR)

// Written by every target: port &31 and &F07D during the target, call count, marker.
// The targets in the RAM banks are poked by the test, they write the same four bytes.
volatile BYTE rec[4];

void target3(void) {
    rec[0] = PORT_MAP;
    rec[1] = F07D;
    rec[2]++;
    rec[3] = 0xC3;
}

// ret[0], ret[1] = port &31, &F07D before, ret[2], ret[3] after.
void call_BANKCALL(void) {
    cb.ret[0] = PORT_MAP;
    cb.ret[1] = F07D;
    BANKCALL(ARG_BYTE(0), (BankTarget)ARG_WORD(1));
    cb.ret[2] = PORT_MAP;
    cb.ret[3] = F07D;
}

void call_JPHLA(void) {
    cb.ret[0] = PORT_MAP;
    cb.ret[1] = F07D;
    JPHLA(ARG_BYTE(0), (BankTarget)ARG_WORD(1));
    cb.ret[2] = PORT_MAP;
    cb.ret[3] = F07D;
}

// The target returns to this thunk: BANKJUMP leaves the stack as it is. ret[0], ret[1] = port &31,
// &F07D before, ret[2], ret[3] after. BUF[0], BUF[1] = port &35 before, after. Port &31 and the ROM
// select are restored afterwards.
void call_BANKJUMP(void) {
    cb.ret[0] = PORT_MAP;
    cb.ret[1] = F07D;
    BUF[0] = PORT_ZMSK;
    BANKJUMP(ARG_BYTE(0), (BankTarget)ARG_WORD(1));
    cb.ret[2] = PORT_MAP;
    cb.ret[3] = F07D;
    BUF[1] = PORT_ZMSK;
    PORT_MAP = cb.ret[0];
    F07D = cb.ret[1];
    PORT_CD = cb.ret[1];
}

void main(void) {
    agentRun();
}
