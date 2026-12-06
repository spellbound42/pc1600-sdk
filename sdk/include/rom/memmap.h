/*-------------------------------------------------------------------------
;  ROM layer: memory layout, slot 2, logical banks, S0
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __pc1600_memmap_included
#define __pc1600_memmap_included

#define S2_SLOT         2       // slot number of S2
#define S2_PAGE         2       // page 2 shows slot 2 in banks 2 and 3
#define S2_BANK_FIRST   2       // first bank of S2 in page 2
#define S2_BANK_LAST    3       // last bank of S2 in page 2
#define S2_ADDR         0x8000  // start address of page 2
#define S2_BANK_SIZE    0x4000  // one bank in page 2, 16 KB

#define PAGE2_ADDR_HIGH         0x80                // upper byte of the start of page 2
#define SLOT_BANK_FIRST(slot)   (((slot) - 1) * 2)  // first bank of slot 1 or 2 in page 2

#define INTERNAL_RAM_KB 16      // user RAM on the main board, in KB

// ADTBL byte (SH C1 p.55): b7 program module, b6-b4 physical bank, b1-b0 slot. Codes seen: 11, 01 S1, 32, 22 S2
#define ADTBL_SLOT      0x03    // slot number of a logical bank, used by sdkIsSlotInS0
#define S0_BANK_LAST    5       // S0 covers the logical banks from S0MTB up to this one

// RESERVE area behind the module header of S0. Empty state: all 00.
#define RESERVE_OFFSET  0x08    // offset from the S0 start
#define RESERVE_SIZE    0xBD    // size in bytes

#endif
