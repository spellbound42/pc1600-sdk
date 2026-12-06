/*-------------------------------------------------------------------------
;  Non invasive check of a RAM module in S2, 32 KB and up
;  (c) spellbound
;
;  Interrupts stay off only while bank 2 or port 28 are changed: S2 can hold
;  user RAM, so the system state is back before each EI.
--------------------------------------------------------------------------*/

#include "cellcheck.h"

#define VBANK_SHIFT     15      // A15 is the lowest vBank bit
#define BANK_SHIFT      14      // A14 selects the bank within a vBank

static USHORT8  page2Bank;

// set by scanCells
static volatile BYTE    faultExpected;
static volatile BYTE    faultActual;


static void enterS2(void) {
    DI();
    page2Bank = BANKREAD(S2_PAGE);
}


static void leaveS2(void) {
    PORT_VBANKSW = 0;
    BANKSET(S2_PAGE, page2Bank);
    EI();
}


// Selects vBank and bank of aLocation, returns the address of the cell.
static volatile BYTE *selectCell(unsigned long aLocation) {
    PORT_VBANKSW = (UCHAR)(aLocation >> VBANK_SHIFT);
    BANKSET(S2_PAGE, S2_BANK_FIRST + ((UCHAR)(aLocation >> BANK_SHIFT) & 1));
    return (volatile BYTE *)(S2_ADDR + ((USHORT16)aLocation & (S2_BANK_SIZE - 1)));
}


// TRUE = a write to aWritten does not hold or also changes aOther. Both keep their value.
// Restoring aWritten also heals aOther if both are the same cell.
// cell itself is volatile: SDCC 4.2.0 otherwise drops the read back of held, as it takes the
// value just written instead of reading the cell (warning 110).
static BOOL collide(unsigned long aWritten, unsigned long aOther) {
    volatile BYTE * volatile cell;
    BYTE            old, inverted, otherOld;
    BOOL            held, otherSame;

    cell = selectCell(aOther);
    otherOld = *cell;

    cell = selectCell(aWritten);
    old = *cell;
    inverted = (BYTE)~old;
    *cell = inverted;
    held = (*cell == inverted);

    cell = selectCell(aOther);
    otherSame = (*cell == otherOld);

    cell = selectCell(aWritten);
    *cell = old;

    return !held || !otherSame;
}


// Each line against both ends of the module, so stuck lines and bridges of
// either polarity show up.
UCHAR checkAddressLines(UCHAR aVBanks) {
    unsigned long   last = ((unsigned long)aVBanks << VBANK_SHIFT) - 1;
    unsigned long   bit;
    UCHAR           line;
    UCHAR           result = NO_ADDRESS_FAULT;

    enterS2();
    for (line = 0, bit = 1; bit <= last; line++, bit <<= 1) {
        if (collide(0, bit) || collide(last, last ^ bit)) {
            result = line;
            break;
        }
    }
    leaveS2();

    return result;
}


// Writes and reads 00, 55, AA, FF on aCount cells, each cell gets its value back.
// Result: address of the first faulty cell, 0 = none. Page 2 never holds address 0.
// In assembler as C takes 10 times as long, about 175 T states per cell here.
// HL = aStart, DE = aCount, result in DE.
static USHORT16 scanCells(volatile BYTE *aStart, USHORT16 aCount) __naked {
    aStart, aCount;
    __asm
    ld      b,d
    ld      c,e
00001$:
    ld      d,(hl)
    ld      e,#0x00
    ld      (hl),e
    ld      a,(hl)
    cp      a,e
    jr      nz,00002$
    ld      e,#0x55
    ld      (hl),e
    ld      a,(hl)
    cp      a,e
    jr      nz,00002$
    ld      e,#0xAA
    ld      (hl),e
    ld      a,(hl)
    cp      a,e
    jr      nz,00002$
    ld      e,#0xFF
    ld      (hl),e
    ld      a,(hl)
    cp      a,e
    jr      nz,00002$
    ld      (hl),d
    inc     hl
    dec     bc
    ld      a,b
    or      a,c
    jr      nz,00001$
    ld      de,#0x0000
    ret
00002$:
    ld      (hl),d
    ld      (_faultActual),a
    ld      a,e
    ld      (_faultExpected),a
    ex      de,hl
    ret
    __endasm;
}


BOOL checkCells(unsigned long aLocation, CellFault *aFault) {
    volatile BYTE   *cell;
    USHORT16        faulty;

    enterS2();
    cell = selectCell(aLocation);
    faulty = scanCells(cell, (USHORT16)CHUNK_SIZE);
    leaveS2();

    if (faulty == 0) {
        return TRUE;
    }
    aFault->location = aLocation + (faulty - (USHORT16)cell);
    aFault->expected = faultExpected;
    aFault->actual = faultActual;
    return FALSE;
}
