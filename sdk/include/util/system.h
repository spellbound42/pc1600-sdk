/*-------------------------------------------------------------------------
;  util layer: system state
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __pc1600_util_system_included
#define __pc1600_util_system_included

#include "../types.h"

// TRUE = no BASIC program is running, also not one that made the CALL.
BOOL sdkIsDirectMode(void);

// The RAM behind the data of the program, up to below PTRG, the lowest work area of the
// peripherals: its start into *aStart. It belongs to the program, the SDK keeps nothing there.
// Result: its size in bytes, 0 if the data reach PTRG. PTRG moves with the peripherals (a CE-1600F
// takes &EBD7-&EFFF), so read it at run time. Valid only with the data in page 3 (&C000-&FFFF).
// The area holds the BASIC variables, which the program overwrites.
USHORT16 sdkReadAvailableRAM(BYTE **aStart);

#endif
