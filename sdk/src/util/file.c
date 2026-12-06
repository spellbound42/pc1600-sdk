/*-------------------------------------------------------------------------
;  util layer: helpers for the file IOCS
;  (c) spellbound
--------------------------------------------------------------------------*/

#include <string.h>
#include "PC1600.h"

#define FIELD_ERROR     0xFF

#ifdef L_sdkPathToFcb
// characters of name and extension besides A-Z, 0-9 and &A6-&DF, wildcards included
static const CHAR nameSigns[] = "`@#$%^&()-_{}'?*";


static BOOL isUpper(CHAR aChar) {
    return aChar >= 'A' && aChar <= 'Z';
}


static BOOL isDigit(CHAR aChar) {
    return aChar >= '0' && aChar <= '9';
}


static BOOL isNameChar(CHAR aChar) {
    return isUpper(aChar) || isDigit(aChar)
        || ((UCHAR)aChar >= 0xA6 && (UCHAR)aChar <= 0xDF)
        || (aChar != 0 && strchr(nameSigns, aChar) != NULL);
}


// Copies *aSrc up to '.' or the end into a field of aSize. Moves *aSrc to the stop.
// Result: number of characters, FIELD_ERROR if too long or a character is not valid.
static USHORT8 copyField(BYTE *aDest, USHORT8 aSize, const CHAR **aSrc) {
    const CHAR *src = *aSrc;
    USHORT8     length = 0;

    for (; *src != 0 && *src != '.'; src++) {
        if (length == aSize || !isNameChar(*src)) {
            return FIELD_ERROR;
        }
        aDest[length++] = *src;
    }
    *aSrc = src;
    return length;
}


// From the first '*' on, the field becomes '?'. TRUE if there was a '*'.
static BOOL expandStar(BYTE *aField, USHORT8 aSize) {
    USHORT8 i;

    for (i = 0; i < aSize; i++) {
        if (aField[i] == '*') {
            memset(aField + i, '?', aSize - i);
            return TRUE;
        }
    }
    return FALSE;
}


BOOL sdkPathToFcb(BYTE *aFCB, const CHAR *aPath) {
    BYTE  *name = aFCB + FCB_FNAM;
    BYTE  *ext = aFCB + FCB_FEXT;
    USHORT8 length;
    BOOL   star;

    memset(aFCB, 0, FCB_SIZE);
    memset(name, ' ', FCB_NAME_SIZE);
    memset(ext, ' ', FCB_EXT_SIZE);

    for (length = 0; *aPath != ':'; aPath++, length++) {
        if (length == FCB_DEVICE_SIZE
                || !(isUpper(*aPath) || (length != 0 && isDigit(*aPath)))) {
            return FALSE;
        }
        aFCB[FCB_FDVNO + length] = *aPath;
    }
    if (length == 0) {
        return FALSE;
    }
    aPath++;

    length = copyField(name, FCB_NAME_SIZE, &aPath);
    if (length == 0 || length == FIELD_ERROR) {
        return FALSE;
    }
    star = expandStar(name, FCB_NAME_SIZE);

    if (*aPath == '.') {
        aPath++;
        if (copyField(ext, FCB_EXT_SIZE, &aPath) == FIELD_ERROR || *aPath != 0) {
            return FALSE;
        }
        expandStar(ext, FCB_EXT_SIZE);
    } else if (star) {
        memset(ext, '?', FCB_EXT_SIZE);
    }
    return TRUE;
}
#endif


#ifdef L_sdkReadAvailableBytes
// aValue * aFactor by shift and add: the 32 bit multiplication of SDCC takes about 260 bytes.
static ULONG32 multiply(ULONG32 aValue, USHORT16 aFactor) {
    ULONG32 product = 0;

    while (aFactor != 0) {
        if (aFactor & 1) {
            product += aValue;
        }
        aValue <<= 1;
        aFactor >>= 1;
    }
    return product;
}


UCHAR sdkReadAvailableBytes(BYTE *aFCB, ULONG32 *aBytes) {
    FileAlloc alloc;
    UCHAR     result = GET_ALLOC(aFCB, &alloc);

    if (result == 0) {
        *aBytes = multiply(multiply(alloc.freeClusters, alloc.sectorsPerCluster), alloc.sectorSize);
    }
    return result;
}
#endif
