/*-------------------------------------------------------------------------
;  SDK test suite: stub of rom/power
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

// Auto power-off check of the application (&F0CB): CF = 1 refuses the power-on without reset.
void refuse(void) __naked {
    __asm
    scf
    ret
    __endasm;
}

// ret[0] = &A5 when the call returned, ret[1], ret[2] = port &31 before and after.
void call_APO(void) {
    cb.ret[1] = PORT_MAP;
    APO();
    cb.ret[2] = PORT_MAP;
    RET_BYTE(0xA5);
}

void call_POCLOS(void) { POCLOS(); RET_BYTE(0xA5); }

void main(void) {
    agentRun();
}
