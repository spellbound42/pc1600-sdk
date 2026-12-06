/*-------------------------------------------------------------------------
;  SDK test suite: stub of rom/display
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

// buf: strings at 128; screen lines (SAVELCD, LOADLCD) and font tables (CGSET80) at 0
#define IN  (BUF + 128)

void call_PRTANK(void)     { RET_BYTE(PRTANK(ARG_BYTE(0))); }
void call_PRTASTR(void)    { RET_PTR(PRTASTR(ARG_BYTE(0), IN)); }
void call_PRTASTR0(void)   { PRTASTR0(IN); }
void call_PRTBSTR(void)    { PRTBSTR(ARG_BYTE(0), IN); }
void call_PRTBSTR0(void)   { PRTBSTR0(IN); }
void call_ERSSTR(void)     { RET_BYTE(ERSSTR(ARG_BYTE(0), ARG_BYTE(1), (SHORT16)ARG_WORD(2), (SHORT16)ARG_WORD(4))); }
void call_RVSCHR(void)     { RET_BYTE(RVSCHR(ARG_BYTE(0), ARG_BYTE(1), ARG_BYTE(2))); }
void call_CRSRSET(void)    { RET_BYTE(CRSRSET(ARG_BYTE(0), ARG_BYTE(1))); }
void call_CRSRPOS(void)    { RET_WORD(CRSRPOS()); }
void call_CRSRSTAT(void)   { CRSRSTAT(ARG_BYTE(0)); }
void call_SETANK(void)     { SETANK(); }
void call_LWIDTH(void)     { LWIDTH(ARG_BYTE(0)); }

void call_CLS(void)        { CLS(); }
void call_BSPCTR(void)     { BSPCTR(ARG_BYTE(0)); }
void call_UPSCRL(void)     { UPSCRL(); }
void call_DWNSCRL(void)    { DWNSCRL(); }
void call_INS1LN(void)     { INS1LN(ARG_BYTE(0)); }
void call_ERS1LN(void)     { ERS1LN(ARG_BYTE(0)); }
void call_SAVELCD(void)    { SAVELCD(ARG_BYTE(0), BUF); }
void call_LOADLCD(void)    { LOADLCD(ARG_BYTE(0), BUF); }

void call_SMBLREAD(void)   { RET_BYTE(SMBLREAD(ARG_BYTE(0))); }
void call_SMBLSET(void)    { SMBLSET(ARG_BYTE(0), ARG_BYTE(1)); }
void call_STATSYMGET(void) { RET_BYTE(STATSYMGET(ARG_BYTE(0))); }
void call_STATSYMSET(void) { STATSYMSET(ARG_BYTE(0), ARG_BYTE(1)); }

void call_CGMODE(void)     { CGMODE(ARG_BYTE(0)); }
void call_CGSET80(void)    { CGSET80(ARG_BYTE(0), BUF); }
void call_CGSET80_NULL(void) { CGSET80(ARG_BYTE(0), 0); }
void call_CGNORM80(void)   { CGNORM80(); }

void main(void) {
    agentRun();
}
