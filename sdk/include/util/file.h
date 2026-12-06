/*-------------------------------------------------------------------------
;  util layer: helpers for the file IOCS
;  (c) spellbound
;
;  Constants of FCB and directory entry: rom/file.h.
--------------------------------------------------------------------------*/

#ifndef __pc1600_util_file_included
#define __pc1600_util_file_included

#include "../types.h"
#include "../rom/file.h"

// Clears the FCB (FCB_SIZE bytes) and fills device, name and extension from "DEV:NAME.EXT",
// by the character rules of BASIC (docs/curated/iocs-files.md, File names):
// - device 1 to 4 characters, the first A-Z, the others A-Z or 0-9
// - name 1 to 8 characters, extension 0 to 3, A-Z, 0-9, `@#$%^&()-_{}' and &A6-&DF
// - wildcards ? and *, as FILES: from the first * on the field becomes ?, a * in the name
//   without an extension gives the extension ???
// Stricter than BASIC: a name longer than 8, an extension longer than 3 and a missing name give
// FALSE, BASIC cuts or fills in.
// FALSE = path not valid, nothing is cut or converted. The FCB content is undefined then.
// From name and extension to text: sdkFcbNameTo83, sdkFcbNameToFilename (util/format.h).
BOOL sdkPathToFcb(BYTE *aFCB, const CHAR *aPath);

// Bytes available on the device of aFCB, as BASIC DSKF. The FCB as for GET_ALLOC, the device
// from sdkPathToFcb for example. Result of GET_ALLOC: 0 = success, then *aBytes is set,
// otherwise FILE_ERR_ bits and *aBytes is unchanged. Its own multiplication, not the 32 bit
// multiplication of SDCC.
UCHAR sdkReadAvailableBytes(BYTE *aFCB, ULONG32 *aBytes);

#endif
