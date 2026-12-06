/*-------------------------------------------------------------------------
;  SDK test suite: stub of util/format
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

// buf: result at 0, input at 128
#define IN  (BUF + 128)

void call_sdkFcbNameTo83(void) { RET_PTR(sdkFcbNameTo83((CHAR *)BUF, IN)); }
void call_sdkFcbNameToFilename(void) { RET_PTR(sdkFcbNameToFilename((CHAR *)BUF, IN)); }
void call_sdkUshortToDec(void) { RET_PTR(sdkUshortToDec((CHAR *)BUF, ARG_WORD(0), ARG_BYTE(2))); }
void call_sdkUlongToDec(void) { RET_PTR(sdkUlongToDec((CHAR *)BUF, ARG_ULONG(0), ARG_BYTE(4))); }
void call_sdkUshortToDecGrouped(void) {
    RET_PTR(sdkUshortToDecGrouped((CHAR *)BUF, ARG_WORD(0), ARG_BYTE(2), (CHAR)ARG_BYTE(3)));
}
void call_sdkUlongToDecGrouped(void) {
    RET_PTR(sdkUlongToDecGrouped((CHAR *)BUF, ARG_ULONG(0), ARG_BYTE(4), (CHAR)ARG_BYTE(5)));
}
void call_sdkByteToHex(void)  { RET_PTR(sdkByteToHex((CHAR *)BUF, ARG_BYTE(0))); }
void call_sdkWordToHex(void)  { RET_PTR(sdkWordToHex((CHAR *)BUF, ARG_WORD(0))); }

void main(void) {
    agentRun();
}
