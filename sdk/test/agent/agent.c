/*-------------------------------------------------------------------------
;  SDK test suite: test agent loop
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "agent.h"

typedef void (*THUNK)(void);

CALLBLOCK cb;


void agentReady(void) __naked {
    __asm
        ret
    __endasm;
}


void agentRun(void) {
    for (;;) {
        agentReady();
        if (cb.cmd == AGENT_CALL) {
            ((THUNK)cb.fn)();
            cb.cmd = AGENT_IDLE;
            cb.count++;
        } else if (cb.cmd == AGENT_EXIT) {
            return;
        }
    }
}
