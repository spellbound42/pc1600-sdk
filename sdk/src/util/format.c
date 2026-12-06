/*-------------------------------------------------------------------------
;  util layer: text formatting without printf
;  (c) spellbound
--------------------------------------------------------------------------*/

#include <string.h>
#include "PC1600.h"

// *aValue / 10 into *aValue. Result: the remainder 0-9.
UCHAR pc1600_divideBy10(ULONG32 *aValue);


#ifdef L_pc1600_divideBy10
// Assembler: the 32 bit division and modulo of SDCC take about 265 bytes, this loop 28. Long
// division bit by bit from the highest byte down, the remainder stays below 20.
UCHAR pc1600_divideBy10(ULONG32 *aValue) __naked {
    aValue;
    __asm
    ld      de, #3
    add     hl, de                  ; HL = aValue, highest byte
    ld      c, #4                   ; bytes
    xor     a, a                    ; remainder
10001$:
    ld      e, (hl)
    ld      b, #8                   ; bits
10002$:
    sla     e                       ; next bit into the remainder, quotient bit 0
    rla
    cp      a, #10
    jr      C, 10003$
    sub     a, #10
    inc     e                       ; quotient bit 1
10003$:
    djnz    10002$
    ld      (hl), e
    dec     hl
    dec     c
    jr      NZ, 10001$
    ret                             ; remainder in A
    __endasm;
}
#endif


#ifdef L_sdkFcbNameTo83
CHAR *sdkFcbNameTo83(CHAR *aBuf, const BYTE *aName) {
    memcpy(aBuf, aName, FCB_NAME_SIZE);
    aBuf[FCB_NAME_SIZE] = '.';
    memcpy(aBuf + FCB_NAME_SIZE + 1, aName + FCB_NAME_SIZE, FCB_EXT_SIZE);
    aBuf[FILENAME83_SIZE - 1] = 0;
    return aBuf;
}
#endif


#ifdef L_sdkFcbNameToFilename
CHAR *sdkFcbNameToFilename(CHAR *aBuf, const BYTE *aName) {
    CHAR    *p = aBuf;
    USHORT8 i;

    for (i = 0; i < FCB_NAME_SIZE && aName[i] != ' '; i++) {
        *p++ = aName[i];
    }
    if (aName[FCB_NAME_SIZE] != ' ') {
        *p++ = '.';
        for (i = FCB_NAME_SIZE; i < FCB_NAME_SIZE + FCB_EXT_SIZE && aName[i] != ' '; i++) {
            *p++ = aName[i];
        }
    }
    *p = 0;
    return aBuf;
}
#endif


#ifdef L_sdkUshortToDec
// sdkUshortToDec and sdkUlongToDec: the same steps, each in its own arithmetic.
CHAR *sdkUshortToDec(CHAR *aBuf, USHORT16 aValue, USHORT8 aWidth) {
    USHORT8 i = aWidth;

    aBuf[i] = 0;
    if (i == 0) {
        return aBuf;
    }
    do {
        aBuf[--i] = '0' + (CHAR)(aValue % 10);
        aValue /= 10;
    } while (aValue != 0 && i != 0);

    if (aValue != 0) {
        memset(aBuf, '*', aWidth);
    } else {
        while (i != 0) {
            aBuf[--i] = ' ';
        }
    }
    return aBuf;
}
#endif


#ifdef L_sdkUlongToDec
CHAR *sdkUlongToDec(CHAR *aBuf, ULONG32 aValue, USHORT8 aWidth) {
    USHORT8 i = aWidth;

    aBuf[i] = 0;
    if (i == 0) {
        return aBuf;
    }
    do {
        aBuf[--i] = '0' + pc1600_divideBy10(&aValue);
    } while (aValue != 0 && i != 0);

    if (aValue != 0) {
        memset(aBuf, '*', aWidth);
    } else {
        while (i != 0) {
            aBuf[--i] = ' ';
        }
    }
    return aBuf;
}
#endif


#ifdef L_sdkUshortToDecGrouped
// sdkUshortToDecGrouped and sdkUlongToDecGrouped: the same steps, each in its own arithmetic.
CHAR *sdkUshortToDecGrouped(CHAR *aBuf, USHORT16 aValue, USHORT8 aWidth, CHAR aSeparator) {
    USHORT8 i = aWidth;
    USHORT8 digits = 0;

    aBuf[i] = 0;
    if (i == 0) {
        return aBuf;
    }
    do {
        if (digits == 3) {
            aBuf[--i] = aSeparator;
            digits = 0;
            if (i == 0) {
                break;
            }
        }
        aBuf[--i] = '0' + (CHAR)(aValue % 10);
        aValue /= 10;
        digits++;
    } while (aValue != 0 && i != 0);

    if (aValue != 0) {
        memset(aBuf, '*', aWidth);
    } else {
        while (i != 0) {
            aBuf[--i] = ' ';
        }
    }
    return aBuf;
}
#endif


#ifdef L_sdkUlongToDecGrouped
CHAR *sdkUlongToDecGrouped(CHAR *aBuf, ULONG32 aValue, USHORT8 aWidth, CHAR aSeparator) {
    USHORT8 i = aWidth;
    USHORT8 digits = 0;

    aBuf[i] = 0;
    if (i == 0) {
        return aBuf;
    }
    do {
        if (digits == 3) {
            aBuf[--i] = aSeparator;
            digits = 0;
            if (i == 0) {
                break;
            }
        }
        aBuf[--i] = '0' + pc1600_divideBy10(&aValue);
        digits++;
    } while (aValue != 0 && i != 0);

    if (aValue != 0) {
        memset(aBuf, '*', aWidth);
    } else {
        while (i != 0) {
            aBuf[--i] = ' ';
        }
    }
    return aBuf;
}
#endif


#ifdef L_sdkByteToHex
static CHAR hexDigit(BYTE aNibble) {
    return aNibble < 10 ? '0' + aNibble : 'A' - 10 + aNibble;
}


CHAR *sdkByteToHex(CHAR *aBuf, BYTE aValue) {
    aBuf[0] = hexDigit(aValue >> 4);
    aBuf[1] = hexDigit(aValue & 0x0F);
    aBuf[2] = 0;
    return aBuf;
}
#endif


#ifdef L_sdkWordToHex
CHAR *sdkWordToHex(CHAR *aBuf, USHORT16 aValue) {
    sdkByteToHex(aBuf, (BYTE)(aValue >> 8));
    sdkByteToHex(aBuf + 2, (BYTE)aValue);
    return aBuf;
}
#endif
