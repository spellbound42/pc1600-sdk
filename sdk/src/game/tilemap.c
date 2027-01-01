/*-------------------------------------------------------------------------
;  game layer: tile maps, a world made of cells
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"

BYTE *_sdkFindTile(const TileMap *aMap, USHORT8 aX, USHORT8 aY);


#ifdef L__sdkFindTile
// Returns the address of a cell, NULL outside the map.
// Assembler: the speed and the size. The 16 bit multiplication of SDCC takes most of the time in C, here
// 8 by 8 bits are enough.
BYTE *_sdkFindTile(const TileMap *aMap, USHORT8 aX, USHORT8 aY) __naked {
    aMap; aX; aY;                               // HL, two bytes on the stack
    __asm
        pop     bc                              ; return address
        pop     de                              ; E = aX, D = aY
        push    bc
        ld      c, (hl)
        inc     hl
        ld      b, (hl)                         ; BC = cells
        inc     hl
        ld      a, e
        cp      a, (hl)                         ; width
        jr      nc, outside
        ld      a, (hl)
        inc     hl
        ld      l, (hl)                         ; height
        ld      h, a                            ; H = width
        ld      a, d
        cp      a, l
        jr      nc, outside
        ld      a, c                            ; BC = cells + aX
        add     a, e
        ld      c, a
        jr      nc, multiply
        inc     b
    multiply:                                   ; HL = H * DE, from the top bit of H on
        ld      e, d
        ld      d, #0                           ; DE = aY
        ld      l, d
        ld      a, #8
    bits:
        add     hl, hl
        jr      nc, zero
        add     hl, de
    zero:
        dec     a
        jr      nz, bits
        add     hl, bc
        ex      de, hl                          ; result in DE
        ret
    outside:
        ld      de, #0
        ret
    __endasm;
}
#endif


#ifdef L_sdkReadTile
BYTE sdkReadTile(const TileMap *aMap, USHORT8 aX, USHORT8 aY) {
    const BYTE *cell = _sdkFindTile(aMap, aX, aY);

    if (cell) {
        return *cell;
    }
    return aMap->outside;
}
#endif


#ifdef L_sdkSetTile
void sdkSetTile(const TileMap *aMap, USHORT8 aX, USHORT8 aY, BYTE aTile) {
    BYTE *cell = _sdkFindTile(aMap, aX, aY);

    if (cell) {
        *cell = aTile;
    }
}
#endif
