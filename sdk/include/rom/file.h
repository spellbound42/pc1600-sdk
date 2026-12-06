/*-------------------------------------------------------------------------
;  ROM layer: file
;  (c) spellbound
;
;  File IOCS, reached through FILE &01DE with the IOCS number in C (TR 3.3.2
;  p.48-52). One wrapper per IOCS routine, named as in the TR, spaces as _.
;  aFCB is the file control block, see docs/curated/iocs-files.md.
;  Result: 0 = success, otherwise the error bits of the file IOCS.
--------------------------------------------------------------------------*/

#ifndef __pc1600_file_included
#define __pc1600_file_included

#include "../types.h"

// --- File control block, TR 3.3.1 p.46. TR names with the prefix FCB_ ---

#define FCB_FLNO        0x00    // file number from OPEN, [SH] &00 = closed
#define FCB_FDVNO       0x01    // device name, 4 bytes, filled with &00
#define FCB_FLMD        0x05    // mode
#define FCB_FBP         0x06    // file buffer pointer
#define FCB_FBRP        0x07    // file buffer read pointer
#define FCB_FSTATUS     0x08    // 1 = EOF on input
#define FCB_FNAM        0x09    // file name, 8 bytes, filled with spaces
#define FCB_FEXT        0x11    // extension, 3 bytes, filled with spaces
#define FCB_FATT        0x14    // attribute
#define FCB_FTIM        0x1F    // time, 2 bytes
#define FCB_FDAT        0x21    // date, 2 bytes
#define FCB_FCLUS       0x23    // first cluster, 2 bytes
#define FCB_FSIZE       0x25    // file size in bytes, 4 bytes
#define FCB_FFRE        0x29    // device work area, 16 bytes
#define FCB_BUFFER      0x39    // file buffer, 256 bytes

#define FCB_DEVICE_SIZE 4       // SDK name: length of FDVNO
#define FCB_NAME_SIZE   8       // SDK name: length of FNAM
#define FCB_EXT_SIZE    3       // SDK name: length of FEXT
#define FCB_SIZE        57      // SDK name: FCB without file buffer
#define FCB_TOTAL_SIZE  313     // SDK name: FCB with file buffer

#define FILE_RECORD_SIZE 256    // SDK name: one record of SEQUENTIAL RD and WR, TR 3.3.2

// --- Directory entry, TR 3.8.3 p.96. SDK names, the TR has none ---

#define DIRENT_SIZE     32      // bytes per entry
#define DIRENT_NAME     0x00    // name 8 and extension 3, filled with spaces
#define DIRENT_ATTR     0x0B    // attribute
#define DIRENT_TIME     0x16    // update time, 2 bytes
#define DIRENT_DATE     0x18    // update date, 2 bytes
#define DIRENT_CLUSTER  0x1A    // first cluster
#define DIRENT_FILESIZE 0x1C    // file size, 4 bytes, low byte first
#define DIRENT_DELETED  0xE5    // [SH] first byte of a deleted entry

// --- Attribute bits of FCB_FATT and DIRENT_ATTR, set by SET_ATTRB. SDK names ---

#define ATTR_READ_ONLY  0x01    // b0, SET "P"
#define ATTR_HIDDEN     0x04    // [SH] b2, not listed by FILES

// --- Error bits in the result of every wrapper below, TR 3.3.2 p.48. SDK names ---

#define FILE_ERR_NO_DEVICE      0x80    // device does not exist
#define FILE_ERR_ACCESS         0x40    // device could not be accessed
#define FILE_ERR_NO_MEDIA       0x20    // no media in the device
#define FILE_ERR_NOT_SUPPORTED  0x10    // routine not supported by the device
#define FILE_ERR_OTHER          0x08    // other
#define FILE_ERR_NO_DATA        0x04    // no data left to read
#define FILE_ERR_FULL           0x02    // no free space on the media
#define FILE_ERR_NOT_FOUND      0x01    // file not found or directory full, end of a search

// Device data of GET ALLOC. Free bytes are sectorSize * sectorsPerCluster * freeClusters,
// see sdkReadAvailableBytes.
typedef struct {
    UCHAR       sectorsPerCluster;
    USHORT16    sectorSize;
    USHORT16    freeClusters;
} FileAlloc;

// All wrappers: result 0 = success, otherwise FILE_ERR_... bits.

UCHAR OPEN_FILE(BYTE *aFCB);
UCHAR CLOSE_FILE(BYTE *aFCB);

// Copies the directory entry of the first or next match to the transfer address.
// No further match: FILE_ERR_NOT_FOUND, see docs/curated/iocs-files.md.
UCHAR SEARCH_FIRST(BYTE *aFCB);
UCHAR SEARCH_NEXT(BYTE *aFCB);

UCHAR DELETE_FILE(BYTE *aFCB);

// One record (FILE_RECORD_SIZE) from or to the transfer address.
UCHAR SEQUENTIAL_RD(BYTE *aFCB);
UCHAR SEQUENTIAL_WR(BYTE *aFCB);

UCHAR CREATE_FILE(BYTE *aFCB);
UCHAR RENAME_FILE(BYTE *aFCB);

// Sets the transfer address.
UCHAR SET_DMA(void *aAddr);

UCHAR GET_ALLOC(BYTE *aFCB, FileAlloc *aAlloc);
// Sets the attribute of the file from FCB_FATT, bits ATTR_...
UCHAR SET_ATTRB(BYTE *aFCB);

// [SH] Logical block count of the file.
UCHAR GET_LENGTH(BYTE *aFCB, ULONG32 *aLength);

#endif
