/*-------------------------------------------------------------------------
;  SDK test suite: stub of rom/serial
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

// ret[0] result, ret[1] the byte of CRCVA and CRCV1
static UCHAR data;

void call_CRESET(void)   { CRESET(ARG_BYTE(0)); }
void call_CWCOM(void)    { CWCOM(ARG_BYTE(0), BUF); }
void call_CRCOM(void)    { RET_PTR(CRCOM(ARG_BYTE(0))); }
void call_CSNDA(void)    { RET_BYTE(CSNDA(ARG_BYTE(0))); }
void call_CRCVA(void)    { data = 0xEE; RET_BYTE(CRCVA(&data)); cb.ret[1] = data; }
void call_CRCVERR(void)  { RET_BYTE(CRCVERR()); }
void call_CRCV1(void)    { data = 0xEE; RET_BYTE(CRCV1(&data)); cb.ret[1] = data; }
void call_CNUMRCV(void)  { RET_WORD(CNUMRCV()); }
void call_CNUMFRE(void)  { RET_WORD(CNUMFRE()); }
void call_CWIDTH(void)   { CWIDTH(ARG_BYTE(0), ARG_BYTE(1)); }
void call_CSETEOL(void)  { CSETEOL(ARG_BYTE(0), ARG_BYTE(1)); }
void call_CZONE(void)    { CZONE(ARG_BYTE(0), ARG_BYTE(1)); }
void call_CRWIDTH(void)  { RET_BYTE(CRWIDTH()); }
void call_CREOL(void)    { RET_BYTE(CREOL()); }
void call_CRZONE(void)   { RET_BYTE(CRZONE()); }
void call_CSNDEOL(void)  { RET_BYTE(CSNDEOL()); }
void call_CSETHS(void)   { CSETHS(); }
void call_CRESHS(void)   { CRESHS(); }
void call_CWOUTS(void)   { CWOUTS(ARG_BYTE(0), ARG_BYTE(1)); }
void call_CRCTRL(void)   { RET_BYTE(CRCTRL(ARG_BYTE(0))); }
void call_CWDEV(void)    { CWDEV(ARG_BYTE(0)); }
void call_CRDEV(void)    { RET_BYTE(CRDEV()); }
void call_CESND(void)    { CESND(ARG_BYTE(0), ARG_BYTE(1), ARG_BYTE(2)); }
void call_CERCV(void)    { CERCV(ARG_BYTE(0), ARG_BYTE(1), ARG_BYTE(2)); }
void call_CSBRK(void)    { RET_BYTE(CSBRK(ARG_BYTE(0))); }
void call_CSRCVB(void)   { RET_BYTE(CSRCVB(ARG_WORD(0))); }
void call_CCLRSB(void)   { CCLRSB(); }
void call_CCLRRB(void)   { CCLRRB(); }

void main(void) {
    agentRun();
}
