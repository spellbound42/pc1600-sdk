/*-------------------------------------------------------------------------
;  Non invasive check of a RAM module in S2, 32 KB and up
;  (c) spellbound
;
;  A location is a physical module address: 2 bits bank offset and vBank on
;  top of the 14 bit offset, so bit n is address line A(n) of the module.
--------------------------------------------------------------------------*/

#ifndef __cellcheck_included
#define __cellcheck_included

#include "PC1600.h"

#define CHUNK_SIZE  0x400UL     // cells per checkCells call

typedef struct {
    unsigned long   location;
    BYTE            expected;
    BYTE            actual;
} CellFault;

// Checks the address lines of aVBanks vBanks. Result: the faulty line A(n), or NO_ADDRESS_FAULT.
#define NO_ADDRESS_FAULT    0xFF
UCHAR checkAddressLines(UCHAR aVBanks);

// Checks CHUNK_SIZE cells from aLocation with 00, 55, AA, FF, each cell keeps its value.
// FALSE = fault, stops at the first one, described in aFault.
BOOL checkCells(unsigned long aLocation, CellFault *aFault);

#endif
