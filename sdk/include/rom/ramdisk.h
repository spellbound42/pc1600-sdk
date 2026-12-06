/*-------------------------------------------------------------------------
;  ROM layer: RAM disk
;  (c) spellbound
;
;  The RAM disk routines &80-&90 [SH] are reached through FILE &01DE, the
;  entry #3,&4008 does not work. See docs/curated/iocs-files.md.
--------------------------------------------------------------------------*/

#ifndef __pc1600_ramdisk_included
#define __pc1600_ramdisk_included

#include "../types.h"

// TRUE = write protected. A module without a valid header counts as not protected.
BOOL WPCHK(USHORT8 aSlot);

// Writes the format row aID (&13 bytes, layout of the header at &8008) to the RAM disk in
// aSlot. Clears FATs, directory and sector 0, data sectors stay. No size and no write
// protect check, no error return.
void SET_ID(USHORT8 aSlot, const BYTE *aID);

// [SH] Initializes the RAM disk in aSlot as type F, aUserPages 16 KB pages stay user RAM.
// TRUE = success, FALSE = error, e.g. too large for the user RAM part [ROM].
BOOL INITMDSK(UCHAR aSlot, UCHAR aUserPages);

#endif
