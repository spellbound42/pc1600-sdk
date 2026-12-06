/*-------------------------------------------------------------------------
;  ROM layer: timer
;  (c) spellbound
;
;  Timer IOCS, reached through TIMER &01D5 with the IOCS number in C (TR 3.9
;  p.104-114). One wrapper per IOCS routine, named as in the TR or the SH.
;  See docs/curated/iocs-timer-sound.md.
;
;  Date and time data: 5 bytes BCD, month, day, hour, minute, second. A
;  nibble of &F keeps the old value on SWRT. Timers use 4 bytes, the read
;  routines of the timers do not write the fifth byte.
--------------------------------------------------------------------------*/

#ifndef __pc1600_timer_included
#define __pc1600_timer_included

#include "../types.h"

// States of SINIT and CRESET (serial.h). SDK names.
#define SINIT_ALL_RESET     0x00    // SINIT state: ALL RESET
#define SINIT_OFF_KEY       0x01    // SINIT state: power-on after the OFF key
#define SINIT_AUTO_OFF      0x02    // SINIT state: power-on after auto power-off

// Initializes timers and analog port, aState as SINIT_...
void SINIT(UCHAR aState);

// Key click.
void SBEEP(void);

// Calendar clock. SWRT destroys the data at aData.
void SWRT(BYTE *aData);
void SRRT(BYTE *aData);

// Wakeup timer. SWWT disables the wakeup interrupt.
void SWWT(const BYTE *aData);
void SRWT(BYTE *aData);

// Alarm1 timer, ON TIME$.
void SWA1T(const BYTE *aData);
void SRA1T(BYTE *aData);

// Alarm2 timer, ALARM$.
void SWA2T(const BYTE *aData);
void SRA2T(BYTE *aData);

// [SH] Password, 8 bytes. SPASSCHK clears the password if it is equal.
void SWPASS(const BYTE *aPassword);
// TRUE = equal.
BOOL SPASSCHK(const BYTE *aPassword);

// Interrupt bits of SWMSK, SRMSK and SRIRQ, TR 3.9 p.109-110. A set bit in the mask allows the
// interrupt (ROM). TR and SH conflict on the 1 s signal, the ROM does not use it: no constant.
#define TIMER_IRQ_WAKEUP    0x80    // b7 wakeup, WAKE$(0)
#define TIMER_IRQ_ALARM1    0x40    // b6 alarm1, ON TIME$
#define TIMER_IRQ_ALARM2    0x20    // b5 alarm2, ALARM$
#define TIMER_IRQ_HALF_SEC  0x02    // b1 0.5 s signal, TR (ROM)
#define TIMER_IRQ_KEYSTAT1  0x01    // b0 KEYSTAT 1 (ROM), SDK name

// Interrupt mask and cause, bits TIMER_IRQ_...
void SWMSK(UCHAR aMask);
UCHAR SRMSK(void);
UCHAR SRIRQ(void);

// Bits of SRINP, TR 3.9 p.111, SH B8 p.27. SDK names.
#define SRINP_CI_LOW        0x20    // b5 CI signal low
#define SRINP_PASSWORD      0x04    // [SH] b2 password set
#define SRINP_ANALOG_RANGE  0x02    // [SH] b1 analog input in range

// Bits SRINP_...
UCHAR SRINP(void);

// Power-on conditions of SWPON and SRPON, a set bit enables, TR 3.9 p.111. SDK names.
#define PON_HOURLY_BEEP     0x08    // b3 beep at every full hour while on
#define PON_WAKEUP_BEEP     0x04    // b2 with PON_WAKEUP: beep each second from 7 s before
#define PON_WAKEUP          0x02    // b1 power-on by the wakeup timer, SWMSK b7 must be set too
#define PON_CI              0x01    // b0 power-on by the CI signal

// Power-on conditions PON_...
void SWPON(UCHAR aConditions);
UCHAR SRPON(void);

// SDK name, [SH] SH B8: reset cause, IOCS &15, see docs/curated/system-startup.md.
// [ROM] The sub-CPU's code: the reset converts it into the start cause (#0,034B).
UCHAR SRRST(void);

// [SH] KEYSTAT 1. SKEYCHK: TRUE = input possible.
BOOL SKEYCHK(void);
UCHAR SKEYGET(void);

// A/D values: main unit voltage, analog input, peripheral voltage.
UCHAR SRA0(void);
UCHAR SRA1(void);
UCHAR SRA2(void);

// Alarm beep bits of SWAB and SRAB, TR 3.9. SDK names.
#define ALARM_BEEP_1        0x01    // b0 alarm1, ON TIME$
#define ALARM_BEEP_2        0x02    // b1 alarm2, ALARM$

// Alarm beep, bits ALARM_BEEP_..., 0 = none.
void SWAB(UCHAR aAlarms);
UCHAR SRAB(void);

// Trigger levels of the analog input.
void SWA1A(UCHAR aUpper, UCHAR aLower);

#endif
