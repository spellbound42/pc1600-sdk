/*-------------------------------------------------------------------------
;  SRAMTEST - non invasive test of a RAM module in S2, 32 KB and up
;  (c) spellbound
;
;  Checks capacity, address lines and each cell with 00, 55, AA, FF. Stops at
;  the first fault. Each cell gets its value back, the module stays usable.
;  Start with CALL &D000. To abort the cell check hold any key: it is read
;  once per vertical bank, a key tapped in between is not seen.
;
;  Compare the capacity with the module, a broken upper address line looks
;  like a smaller module. Save important data first: a power loss during the
;  test damages the cell under test.
--------------------------------------------------------------------------*/

#include <stdio.h>
#include "PC1600.h"
#include "cellcheck.h"

#define VBANK_SIZE      (1UL << 15)
#define PROGRESS_LINE   2


static BOOL isPowerOfTwo(UCHAR aValue) {
    return (aValue & (aValue - 1)) == 0;
}


// Runs over all cells. FALSE = fault or abort, reported on the screen.
static BOOL checkAllCells(UCHAR aVBanks) {
    unsigned long   capacity = (unsigned long)aVBanks * VBANK_SIZE;
    unsigned long   location;
    CellFault       fault;

    for (location = 0; location < capacity; location += CHUNK_SIZE) {
        if ((location & (VBANK_SIZE - 1)) == 0) {
            if (KEYDIRECT() != KEY_NONE) {
                sdkClearScreen();
                printf("Aborted at &%05lX", location);
                return FALSE;
            }
            CRSRSET(0, PROGRESS_LINE);
            printf("Vertical bank %u/%u", (UCHAR)(location / VBANK_SIZE) + 1, aVBanks);
        }

        if (!checkCells(location, &fault)) {
            sdkClearScreen();
            printf("Cell fault at &%05lX\n", fault.location);
            printf("vBank %u bank %u &%04X\n",
                   (UCHAR)(fault.location / VBANK_SIZE),
                   S2_BANK_FIRST + ((UCHAR)(fault.location >> 14) & 1),
                   S2_ADDR + ((USHORT16)fault.location & (S2_BANK_SIZE - 1)));
            printf("Wrote &%02X read &%02X", fault.expected, fault.actual);
            return FALSE;
        }
    }
    return TRUE;
}


static void run(void) {
    UCHAR   vBanks, line;

    sdkClearScreen();
    printf("analyzing ...");

    if (!sdkIsWritableRAM(S2_SLOT)) {
        sdkClearScreen();
        printf("No writable RAM in S2");
        return;
    }
    vBanks = sdkDetectVBanks();

    sdkClearScreen();
    printf("Capacity %uKB\n", vBanks * VBANK_KB);
    if (!isPowerOfTwo(vBanks)) {
        printf("Not supported");
        return;
    }

    line = checkAddressLines(vBanks);
    if (line != NO_ADDRESS_FAULT) {
        printf("Address fault A%u", line);
        return;
    }
    printf("Address lines OK\n");

    if (checkAllCells(vBanks)) {
        CRSRSET(0, PROGRESS_LINE);
        // covers the longest progress text, Vertical bank 32/32
        printf("All cells OK       ");
    }
}


void main(void) {
    // ENTER of the CALL must not abort the check
    sdkWaitKeyRelease();

    run();

    // keys pressed so far must not reach the BASIC prompt
    sdkWaitKeyRelease();
}
