/*-------------------------------------------------------------------------
;  ROM layer: power
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __pc1600_power_included
#define __pc1600_power_included

#include "../types.h"

// [SH] Auto power-off. If the power-on conditions hold (same devices and modules,
// batteries full), the program continues after the next power-on (SH B2 p.11).
// [ROM] #0,0B66: returns at once while BREAK/ON is held. After ON it returns only if the auto
// power-off check at &F0CB returns CF = 0, else the computer starts without resume.
void APO(void);

// [SH] Closes all open files and powers off. [ROM] #0,101A: returns at once with b2 of &F07B
// set (OFF key disabled). Otherwise no return, after ON the computer starts without resume.
void POCLOS(void);

#endif
