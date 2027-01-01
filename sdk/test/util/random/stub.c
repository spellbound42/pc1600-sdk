/*-------------------------------------------------------------------------
;  SDK test suite: stub of util/random
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

// args[0-1]: seed
void call_sdkSetRandomSeed(void) { sdkSetRandomSeed(ARG_WORD(0)); }
void call_sdkRandomByte(void)    { RET_BYTE(sdkRandomByte()); }

// The next 256 numbers in buf
void call_fill(void) {
    USHORT16 n;

    for (n = 0; n < 256; n++) {
        BUF[n] = sdkRandomByte();
    }
}

// args[0-1]: so many numbers are left out
void call_skip(void) {
    USHORT16 n;

    for (n = ARG_WORD(0); n; n--) {
        sdkRandomByte();
    }
}

void main(void) {
    agentRun();
}
