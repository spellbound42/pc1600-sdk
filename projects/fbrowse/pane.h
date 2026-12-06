/*-------------------------------------------------------------------------
;  fbrowse: pane model, device, list of entries, cursor
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __fbrowse_pane_included
#define __fbrowse_pane_included

#include "PC1600.h"

#ifndef PANE_MAX_ENTRIES
#define PANE_MAX_ENTRIES    64      // fewer if a peripheral takes RAM, see paneInit. The Makefile
#endif                              // may set it per variant, at most 255 (UCHAR)
#define ENTRY_NAME_SIZE     11      // name and extension as in the directory entry

#define ENTRY_PROTECTED     ATTR_READ_ONLY  // flags b0
#define ENTRY_MARKED        0x80            // flags b7. Subdirectories: rows 1..paneDirs, no flag

// Devices in the order of the DEV key
#define DEVICE_NONE     0
#define DEVICE_S2       1
#define DEVICE_S3       2
#define DEVICE_X        3
#define DEVICE_COUNT    4       // a power of 2: DEV wraps with a mask

#if defined(FEATURE_FILTER) && !defined(FEATURE_DIRS)
#error "FEATURE_FILTER needs FEATURE_DIRS: F6 takes the place of '..'"
#endif
#define PANE_FILTER_SIZE    13      // "NAME.EXT" and its end

typedef struct {
    BYTE    name[ENTRY_NAME_SIZE];
    BYTE    flags;
} Entry;

// Row 0 of a pane is the device entry, row n (1..count) is entries[n - 1].
typedef struct {
    UCHAR   device;
    UCHAR   status;         // result of the last read, 0 or FILE_ERR_ bits
    BOOL    truncated;      // more than paneMaxEntries files
    UCHAR   count;
    UCHAR   cursor;         // row of the file, 1..count, 0 = no file
    UCHAR   top;            // first row shown, from 1
    UCHAR   generation;     // counts the reads, tells a new list from the old one
    UCHAR   freeStatus;     // result of GET ALLOC, 0 or FILE_ERR_ bits
    ULONG32 freeBytes;      // valid if freeStatus is 0
    Entry   *entries;       // paneMaxEntries entries, set by paneInit
#ifdef FEATURE_DIRS
    UCHAR   dirs;           // rows 1..dirs are subdirectories (S3)
#endif
#ifdef FEATURE_FILTER
    CHAR    filter[PANE_FILTER_SIZE];   // the mask as typed, "" = no filter
    BYTE    mask[ENTRY_NAME_SIZE];      // the mask as name and extension, '?' matches any
#endif
} Pane;

// The number of subdirectories of a pane, they come first. FB without directories: none.
#ifdef FEATURE_DIRS
#define paneDirs(aPane)     ((aPane)->dirs)
#else
#define paneDirs(aPane)     0
#endif

extern const CHAR * const paneDeviceName[DEVICE_COUNT];

extern UCHAR paneMaxEntries;    // entries per pane, set by paneInit

// Gives aPanes[0] and aPanes[1] their entries in the RAM behind the data, up to the work areas of
// the peripherals (PTRG), at most PANE_MAX_ENTRIES each. A CE-1600F takes 1065 bytes there.
void paneInit(Pane *aPanes);

// Reads the list and the free space of aPane->device, cursor to the first file.
// Result: aPane->status.
UCHAR paneRead(Pane *aPane);

// As paneRead, but the cursor stays on its row as far as the new list allows.
UCHAR paneReread(Pane *aPane);

// The entry of the file in row aRow (1..count).
Entry *paneEntry(const Pane *aPane, UCHAR aRow);

// Fills aFCB (FCB_SIZE bytes) with the device of aPane and the name of the file in row aRow
// (1..count).
void paneFileFcb(const Pane *aPane, UCHAR aRow, BYTE *aFCB);

// Fills aFCB with the device of aPane and the name and extension from aName (11 bytes).
void paneNameFcb(const Pane *aPane, const BYTE *aName, BYTE *aFCB);

// Reads the directory entry of the file in row aRow (1..count) into aDirent (DIRENT_SIZE bytes).
// Result: 0 or FILE_ERR_ bits.
UCHAR paneReadDirent(const Pane *aPane, UCHAR aRow, BYTE *aDirent);

#define PANE_SIZE_UNKNOWN   0xFFFFFFFFUL

// The sizes of the files of aPane, index row - 1, PANE_SIZE_UNKNOWN if not found. One pass over
// the directory, again only when aPane or its list changed or the buffer was taken for records.
const ULONG32 *paneSizes(const Pane *aPane);

// The record buffer (FILE_RECORD_SIZE bytes). It shares its room with the sizes, which are read
// again after it was taken.
BYTE *paneRecordBuffer(void);

#ifdef FEATURE_DIRS
#define PANE_PATH_SIZE  27      // the prompt of the MEP has up to 26 characters

// The current S3 directory, read by paneRead: the prompt of the MEP without '>', "S3:/DEV/ASM".
// At most one pane shows S3, the directory is global for the device.
extern CHAR panePath[PANE_PATH_SIZE];

// TRUE if aPane shows S3 in a subdirectory: - goes up.
BOOL paneInSubdir(const Pane *aPane);

// CDIR of the MEP with aPath ("GAMES.DIR", ".."), then paneRead. Result: TRUE if CDIR succeeded.
BOOL paneChangeDir(Pane *aPane, const CHAR *aPath);
#endif

#endif
