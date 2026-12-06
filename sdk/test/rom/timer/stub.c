/*-------------------------------------------------------------------------
;  SDK test suite: stub of rom/timer
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

// buf: date and time data, password
void call_SINIT(void)    { SINIT(ARG_BYTE(0)); }
void call_SBEEP(void)    { SBEEP(); }
void call_SWRT(void)     { SWRT(BUF); }
void call_SRRT(void)     { SRRT(BUF); }
void call_SWWT(void)     { SWWT(BUF); }
void call_SRWT(void)     { SRWT(BUF); }
void call_SWA1T(void)    { SWA1T(BUF); }
void call_SRA1T(void)    { SRA1T(BUF); }
void call_SWA2T(void)    { SWA2T(BUF); }
void call_SRA2T(void)    { SRA2T(BUF); }
void call_SWPASS(void)   { SWPASS(BUF); }
void call_SPASSCHK(void) { RET_BYTE(SPASSCHK(BUF)); }
void call_SWMSK(void)    { SWMSK(ARG_BYTE(0)); }
void call_SRMSK(void)    { RET_BYTE(SRMSK()); }
void call_SRIRQ(void)    { RET_BYTE(SRIRQ()); }
void call_SRINP(void)    { RET_BYTE(SRINP()); }
void call_SWPON(void)    { SWPON(ARG_BYTE(0)); }
void call_SRPON(void)    { RET_BYTE(SRPON()); }
void call_SRRST(void)    { RET_BYTE(SRRST()); }
void call_SKEYCHK(void)  { RET_BYTE(SKEYCHK()); }
void call_SKEYGET(void)  { RET_BYTE(SKEYGET()); }
void call_SRA0(void)     { RET_BYTE(SRA0()); }
void call_SRA1(void)     { RET_BYTE(SRA1()); }
void call_SRA2(void)     { RET_BYTE(SRA2()); }
void call_SWAB(void)     { SWAB(ARG_BYTE(0)); }
void call_SRAB(void)     { RET_BYTE(SRAB()); }
void call_SWA1A(void)    { SWA1A(ARG_BYTE(0), ARG_BYTE(1)); }

// The harness sets the clock after each resume: write and read back within one call.
// buf+0 data for SWRT, buf+8 read back
void call_SWRT_SRRT(void) { SWRT(BUF); SRRT(BUF + 8); }
// buf+0 first read, buf+8 the read after the next change of the seconds
void call_SRRT_TICK(void) {
    SRRT(BUF);
    do { SRRT(BUF + 8); } while (BUF[8 + 4] == BUF[4]);
}

void call_KEYGET(void)   { RET_BYTE(KEYGET()); }

void main(void) {
    agentRun();
}
