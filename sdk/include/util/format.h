/*-------------------------------------------------------------------------
;  util layer: text formatting without printf
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __pc1600_util_format_included
#define __pc1600_util_format_included

#include "../types.h"
#include "../rom/file.h"

// Buffer sizes in bytes, &00 included
#define FILENAME83_SIZE     (FCB_NAME_SIZE + 1 + FCB_EXT_SIZE + 1)  // sdkFcbNameTo83 ...
#define DEC_SIZE(width)     ((width) + 1)                           // sdkUshortToDec ... Grouped
#define DEC_USHORT_DIGITS   5                                       // digits of the largest USHORT16
#define DEC_ULONG_DIGITS    10                                      // digits of the largest ULONG32
#define HEX_BYTE_SIZE       3                                       // sdkByteToHex
#define HEX_WORD_SIZE       5                                       // sdkWordToHex

// "NAME    .EXT" from 11 bytes of name and extension (directory entry or FCB), the fixed width
// form for lists. aBuf takes FILENAME83_SIZE. Result: aBuf. From a path to an FCB: sdkPathToFcb
// (util/file.h).
CHAR *sdkFcbNameTo83(CHAR *aBuf, const BYTE *aName);

// "NAME.EXT" from 11 bytes of name and extension (directory entry or FCB), the file name as it is
// written: without the fill blanks, without the '.' if the extension is empty. Device and
// "NAME.EXT" give the FCB back with sdkPathToFcb (util/file.h). aBuf takes FILENAME83_SIZE.
// Result: aBuf. Name or extension end at the first blank; wildcards such as '?' are copied.
CHAR *sdkFcbNameToFilename(CHAR *aBuf, const BYTE *aName);

// aValue in decimal, right aligned in aWidth characters, then &00. aBuf takes DEC_SIZE(aWidth).
// If it does not fit, aWidth '*'. aWidth 0 gives an empty string. Result: aBuf.
// 16 bit arithmetic of SDCC.
CHAR *sdkUshortToDec(CHAR *aBuf, USHORT16 aValue, USHORT8 aWidth);

// As sdkUshortToDec for a ULONG32. Its own division by 10, not the 32 bit division of SDCC.
CHAR *sdkUlongToDec(CHAR *aBuf, ULONG32 aValue, USHORT8 aWidth);

// As sdkUshortToDec, with aSeparator between groups of three digits ("65,535"). aSeparator is a
// printable character, such as ',', '.' or ' '. The separators count to aWidth.
CHAR *sdkUshortToDecGrouped(CHAR *aBuf, USHORT16 aValue, USHORT8 aWidth, CHAR aSeparator);

// As sdkUshortToDecGrouped for a ULONG32 ("4,294,967,295"). Division as sdkUlongToDec.
CHAR *sdkUlongToDecGrouped(CHAR *aBuf, ULONG32 aValue, USHORT8 aWidth, CHAR aSeparator);

// aValue as two hex digits, then &00. aBuf takes HEX_BYTE_SIZE. Result: aBuf.
CHAR *sdkByteToHex(CHAR *aBuf, BYTE aValue);

// aValue as four hex digits, then &00. aBuf takes HEX_WORD_SIZE. Result: aBuf.
CHAR *sdkWordToHex(CHAR *aBuf, USHORT16 aValue);

#endif
