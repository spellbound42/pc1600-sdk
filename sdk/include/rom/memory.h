/*-------------------------------------------------------------------------
;  ROM layer: memory
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __pc1600_memory_included
#define __pc1600_memory_included

#include "../types.h"

// Results of MEMORYCHK. SDK names.
#define MEM_NONE    0x00        // no memory at this address
#define MEM_IS_ROM  0x02        // bit b1 of the result

USHORT8 BANKREAD(USHORT8 aPage);

// [RESOLVED] TR 3.12.3 p.131: CF = 1 for an invalid page, so FALSE. [ROM] #0,08E7 never sets CF, the result is
// always TRUE. The page is not checked: 0 selects page 0, 4 and above select page 3.
BOOL BANKSET(USHORT8 aPage, USHORT8 aMainBank);

// aAddrHigh = upper address byte, &40-&B8. Result MEM_NONE, otherwise bits, see MEM_IS_ROM.
UCHAR MEMORYCHK(USHORT8 aBank, UCHAR aAddrHigh);

void SSLOTMP(void);

void SETPRSLOT(void);

// Last half of slot 1: 0 = bank 1 page 2, 1 = also bank 1 page 1 (TR 3.12.3 p.132).
void SLOT1MAP(UCHAR aMapping);

// Slot 2: 0 = banks 2 and 3 page 2, 1 = first half also bank 1 page 0, 2 = first half
// also bank 1 page 1 (unless used by slot 1), last half also bank 1 page 0 (TR p.133).
void SLOT2MAP(UCHAR aMapping);

// [SH] Assigns aSize bytes of RAM to aModule: 0 standard system RAM, 1-7 ROM bank 1-7 at
// &4000, 8-&0E ROM bank 1-7 at &6000, &0F COM buffer, &10 file buffer. The start is then
// in PTR1.. (&F02E + 2 * aModule).
void EXROMWK(UCHAR aModule, USHORT16 aSize);

#endif
