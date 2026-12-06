/*-------------------------------------------------------------------------
;  util layer: memory configuration: banks, slots, vertical banks of a module in S2
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __pc1600_util_memory_included
#define __pc1600_util_memory_included

#include "../types.h"

// Selects aBank in aPage, returns the bank selected before.
USHORT8 sdkSelectBank(USHORT8 aPage, USHORT8 aBank);

// TRUE = writable RAM module in slot aSlot (1 or 2). Changes nothing on the module.
BOOL sdkIsWritableRAM(USHORT8 aSlot);

// TRUE = S0 covers a logical bank of slot aSlot (1 or 2). Uses ADTBL_SLOT. S0MTB 0 means unused: FALSE. Reads the system
// addresses, so the result shows the modules as at the last reset or SSLOTMP, not as they are now.
BOOL sdkIsSlotInS0(USHORT8 aSlot);

// RAM part of slot aSlot (1 or 2) in KB, as &F055 and &F05B hold it (docs/curated/memory.md).
// 0 with a file header. With a program module all RAM of the slot, the program part included.
// Without program modules the user RAM is INTERNAL_RAM_KB plus this value of both slots.
USHORT16 sdkReadSlotRAMKB(USHORT8 aSlot);

// a vBank is a value of port &28, 32 KB of the module
#define VBANK_KB        32
#define VBANKS_MAX      32      // [ROM] the RAM disk code writes &28 up to &1F, 1 MB. SH: 0-7

// Capacity of the module in S2 in vBanks, 1 to VBANKS_MAX. Check first with sdkIsWritableRAM.
// Probes the first byte of each vBank. Condition above the capacity of the module: it mirrors
// lower vBanks, starting at vBank 0, or a byte written there does not read back as written, also
// not right after the write (an open data bus can hold the value). Without vertical banking the
// result is 1.
// Interrupts are off during the probe. Afterwards module content, bank of page 2 and interrupt
// state are as before. Port &28 is 0, as after each FILE call. No read of the port is documented.
USHORT8 sdkDetectVBanks(void);

#endif
