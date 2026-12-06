/*-------------------------------------------------------------------------
;  ROM layer: beep
;  (c) spellbound
;
;  TR 3.10 p.114-116, see docs/curated/iocs-timer-sound.md.
;  Tone &00-&FF: frequency = 1300000 / (166 + 22 * tone) Hz.
;  Duration &0000-&FEFF: duration = aDuration / frequency s.
--------------------------------------------------------------------------*/

#ifndef __pc1600_beep_included
#define __pc1600_beep_included

#include "../types.h"

// aCount beeps, also when BEEP OFF is set (TR 3.10 p.115). TRUE = stopped by BREAK.
// [RESOLVED] [ROM] #3a,5E96: BOUT reads no BEEP OFF, like SOUT. BEEP OFF is b6 = 0 of port &18,
// set by BONOFF, which blocks the buzzer for both [SH]. 6/64 s pause between the beeps.
BOOL BOUT(UCHAR aTone, USHORT16 aDuration, USHORT16 aCount);

// One beep. TRUE = stopped by BREAK.
BOOL SOUT(UCHAR aTone, USHORT16 aDuration);

// Waits aTime/64 s. TRUE = stopped by BREAK.
BOOL SWAIT(USHORT16 aTime);

// Beep off (TRUE) or on. Sets b0 of MODEF, which BONOFF reads.
void BONOFF(BOOL aOff);

// [SH] Beep on.
void BON(void);

// [SH] Buzzer on, the beep stays. [ROM] #3a,5F39: port &18 b7 and b6 set, then BONOFF.
void BUZON(void);

#endif
