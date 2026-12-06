/*-------------------------------------------------------------------------
;  fbrowse: pane model
;  (c) spellbound
--------------------------------------------------------------------------*/

#include <string.h>
#ifdef FEATURE_SORT
#include <stdlib.h>
#endif
#include "pane.h"

const CHAR * const paneDeviceName[DEVICE_COUNT] = { "", "S2", "S3", "X" };

static const CHAR * const devicePattern[DEVICE_COUNT] = { "", "S2:*", "S3:*", "X:*" };

static BYTE fcb[FCB_SIZE];
static BYTE dirent[DIRENT_SIZE];

// Sizes of one pane or a record: never needed at the same time (PANE_MAX_ENTRIES * 4 >= 256)
static union {
    ULONG32 size[PANE_MAX_ENTRIES];
    BYTE    record[FILE_RECORD_SIZE];
} buffer;
UCHAR               paneMaxEntries;
static const Pane   *sizeOwner;         // NULL: the buffer holds no sizes
static UCHAR        sizeGeneration;


void paneInit(Pane *aPanes) {
    Entry       *entries;
    USHORT16    free = sdkReadAvailableRAM((BYTE **)&entries);     // behind the data, below PTRG
    UCHAR       count = 0;

    while (count < PANE_MAX_ENTRIES && free >= 2 * sizeof(Entry)) {
        free -= 2 * sizeof(Entry);
        count++;
    }
    paneMaxEntries = count;
    aPanes[0].entries = entries;
    aPanes[1].entries = entries + count;
}


Entry *paneEntry(const Pane *aPane, UCHAR aRow) {
    return aPane->entries + aRow - 1;
}


#ifdef FEATURE_DIRS
// MEP (r3, r4, host drive of the emulator): CDIR, DIRMODE, FILEMODE in bank 7
#define MEP_BANK        7
#define MEP_CDIR        0x4020      // DE = path, B = length
#define MEP_DIRMODE     0x4023      // SEARCH FIRST/NEXT list the subdirectories
#define MEP_FILEMODE    0x4026      // SEARCH FIRST/NEXT list the files
#define MEP_PROMPT      0xFB10      // after CDIR: "S3:/DEV/ASM>", root "S3:>" (MEP r3: "S3:/>"), cut to 26
                                    // characters from the left with "..." ("...EEP4/DEEP5>")
#define MEP_ERROR       0xF89B      // BASIC error number of CDIR
#define EXROM_IDS       0xF0AE      // modules at &4000, b0 = bank 7: the MEP

CHAR panePath[PANE_PATH_SIZE];


// CDIR of the MEP. The error number goes to MEP_ERROR.
static void mepCdir(UCHAR aLength, const CHAR *aPath) __naked {
    aLength, aPath;
    __asm
    push    ix
    ld      b, a                ; B = length, DE = path
    exx
    ld      hl, #MEP_CDIR       ; HL2 = address
    exx
    .db     0x08                ; EX AF,AF2
    ld      a, #MEP_BANK        ; A2 = bank
    .db     0x08
    call    ROM_BANKCALL
    pop     ix
    ret
    __endasm;
}


// CDIR with aPath. Result: TRUE if it succeeded. panePath holds the directory after it.
static BOOL changeDir(const CHAR *aPath) {
    const CHAR  *prompt = (const CHAR *)MEP_PROMPT;
    UCHAR       i;

    *(UCHAR *)MEP_ERROR = 0;
    mepCdir(strlen(aPath), aPath);
    for (i = 0; i < PANE_PATH_SIZE - 1 && prompt[i] != '>' && prompt[i] != '\r'; i++) {
        panePath[i] = prompt[i];
    }
    panePath[i] = 0;
    return *(UCHAR *)MEP_ERROR == 0;
}


BOOL paneInSubdir(const Pane *aPane) {
    return aPane->device == DEVICE_S3 && aPane->status == 0 && strlen(panePath) > 4;   // root "S3:" or "S3:/"
}


BOOL paneChangeDir(Pane *aPane, const CHAR *aPath) {
    BOOL    changed = changeDir(aPath);

    paneRead(aPane);
    return changed;
}
#endif


#ifdef FEATURE_FILTER
// TRUE if the name and extension aName (11 bytes) match aMask, '?' matches any character.
static BOOL matches(const BYTE *aMask, const BYTE *aName) {
    UCHAR   i;

    for (i = 0; i < ENTRY_NAME_SIZE; i++) {
        if (aMask[i] != '?' && aMask[i] != aName[i]) {
            return FALSE;
        }
    }
    return TRUE;
}
#endif


#ifdef FEATURE_SORT
// qsort order of two entries: by name and extension, the flags do not count.
static int compareEntries(const void *aLeft, const void *aRight) {
    return memcmp(aLeft, aRight, ENTRY_NAME_SIZE);
}
#endif


UCHAR paneRead(Pane *aPane) {
    Entry   *entry = aPane->entries;
    UCHAR   result = 0;
#ifdef FEATURE_DIRS
    BOOL    dirMode = FALSE;
#endif

    aPane->generation++;
    aPane->count = 0;
    aPane->truncated = FALSE;
    aPane->cursor = 0;
    aPane->top = 1;
#ifdef FEATURE_DIRS
    aPane->dirs = 0;
#endif

    if (aPane->device != DEVICE_NONE) {
        sdkPathToFcb(fcb, devicePattern[aPane->device]);
#ifdef FEATURE_DIRS
        // S3 with the MEP: a first pass in DIRMODE reads the subdirectories, FILEMODE always
        // follows. One loop for both passes: as a function of its own SDCC makes FB larger.
        if (aPane->device == DEVICE_S3 && (*(UCHAR *)EXROM_IDS & 0x01)) {
            if (!changeDir(".")) {      // the prompt shows the current directory
                changeDir("/");         // it is gone, e.g. another stick
            }
            BANKCALL(MEP_BANK, (BankTarget)MEP_DIRMODE);
            dirMode = TRUE;
        }
    pass:
#endif
        SET_DMA(dirent);
        for (result = SEARCH_FIRST(fcb); result == 0; result = SEARCH_NEXT(fcb)) {
            if (dirent[DIRENT_ATTR] & ATTR_HIDDEN) {
                continue;               // as FILES
            }
#ifdef FEATURE_FILTER
            if (!dirMode && aPane->filter[0] && !matches(aPane->mask, dirent + DIRENT_NAME)) {
                continue;               // the subdirectories are not filtered
            }
#endif
            if (aPane->count == paneMaxEntries) {
                aPane->truncated = TRUE;
                break;
            }
            memcpy(entry->name, dirent + DIRENT_NAME, ENTRY_NAME_SIZE);
            entry->flags = dirent[DIRENT_ATTR] & ENTRY_PROTECTED;
            entry++;
            aPane->count++;
        }
        if (result == FILE_ERR_NOT_FOUND) {
            result = 0;                 // end of the search
        }
#ifdef FEATURE_DIRS
        if (dirMode) {
            BANKCALL(MEP_BANK, (BankTarget)MEP_FILEMODE);
            dirMode = FALSE;
            aPane->dirs = aPane->count;
            if (result == 0) {
                goto pass;
            }
        }
#endif
#ifdef FEATURE_SORT
        // the subdirectories and the files each in name order, the subdirectories first
        qsort(aPane->entries, paneDirs(aPane), sizeof(Entry), compareEntries);
        qsort(aPane->entries + paneDirs(aPane), aPane->count - paneDirs(aPane), sizeof(Entry),
              compareEntries);
#endif
        if (aPane->count > 0) {
            aPane->cursor = 1;
        }
        aPane->freeStatus = sdkReadAvailableBytes(fcb, &aPane->freeBytes);
    }
    aPane->status = result;
    return result;
}


UCHAR paneReread(Pane *aPane) {
    UCHAR   cursor = aPane->cursor;
    UCHAR   top = aPane->top;
    UCHAR   result = paneRead(aPane);

    if (cursor > aPane->count) {
        cursor = aPane->count;
    }
    if (cursor == 0) {
        cursor = aPane->cursor;         // the list was empty: the first file, if there is one
    }
    if (top > cursor) {
        top = cursor ? cursor : 1;
    }
    aPane->cursor = cursor;
    aPane->top = top;
    return result;
}


void paneNameFcb(const Pane *aPane, const BYTE *aName, BYTE *aFCB) {
    sdkPathToFcb(aFCB, devicePattern[aPane->device]);
    memcpy(aFCB + FCB_FNAM, aName, ENTRY_NAME_SIZE);
}


void paneFileFcb(const Pane *aPane, UCHAR aRow, BYTE *aFCB) {
    paneNameFcb(aPane, paneEntry(aPane, aRow)->name, aFCB);
}


UCHAR paneReadDirent(const Pane *aPane, UCHAR aRow, BYTE *aDirent) {
    paneFileFcb(aPane, aRow, fcb);
    SET_DMA(aDirent);
    return SEARCH_FIRST(fcb);
}


const ULONG32 *paneSizes(const Pane *aPane) {
#ifndef FEATURE_SORT
    UCHAR   i;
#endif

    if (sizeOwner == aPane && sizeGeneration == aPane->generation) {
        return buffer.size;
    }
    memset(buffer.size, 0xFF, sizeof(buffer.size));     // PANE_SIZE_UNKNOWN
    sizeOwner = aPane;
    sizeGeneration = aPane->generation;
    if (aPane->count) {
        sdkPathToFcb(fcb, devicePattern[aPane->device]);
        SET_DMA(dirent);
        for (UCHAR result = SEARCH_FIRST(fcb); result == 0; result = SEARCH_NEXT(fcb)) {
#ifdef FEATURE_SORT
            // the files are sorted: a binary search, not a pass over the list per entry
            const Entry *files = aPane->entries + paneDirs(aPane);
            const Entry *found = bsearch(dirent + DIRENT_NAME, files, aPane->count - paneDirs(aPane),
                                         sizeof(Entry), compareEntries);
            if (found) {
                buffer.size[found - aPane->entries] = *(ULONG32 *)(dirent + DIRENT_FILESIZE);
            }
#else
            for (i = paneDirs(aPane); i < aPane->count; i++) {
                if (memcmp(paneEntry(aPane, i + 1)->name, dirent + DIRENT_NAME, ENTRY_NAME_SIZE) == 0) {
                    buffer.size[i] = *(ULONG32 *)(dirent + DIRENT_FILESIZE);
                    break;
                }
            }
#endif
        }
    }
    return buffer.size;
}


BYTE *paneRecordBuffer(void) {
    sizeOwner = NULL;
    return buffer.record;
}
