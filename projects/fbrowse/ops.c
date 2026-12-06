/*-------------------------------------------------------------------------
;  fbrowse: file operations with their dialogs
;  (c) spellbound
--------------------------------------------------------------------------*/

#include <string.h>
#include "ops.h"
#include "view.h"
#include "menu.h"

#define NAME_INPUT_MAX  12              // "NAME.EXT"
#define FCB_NEW_NAME    FCB_FFRE        // RENAME FILE: new name at FCB+&29

#define COPY_DONE       0
#define COPY_SKIP       1               // file left out, go on
#define COPY_STOP       2               // ESC or BREAK during the copy, stop all
#define COPY_END        3               // BREAK in a dialog, the program ends

static BYTE fcb[FCB_TOTAL_SIZE];        // the file worked on, copy source
static BYTE nameFcb[FCB_TOTAL_SIZE];    // new name, copy target
static CHAR text[LCD_COLUMNS + 1];
static CHAR name[FILENAME83_SIZE];
static CHAR input[NAME_INPUT_MAX + 1];


// Waits for a function key with a label in aMenu, or BREAK. Result: its key code.
static UCHAR waitMenuKey(Menu aMenu) {
    UCHAR   key;

    for (;;) {
        key = KEYGET();
        if (key == KEY_BREAK) {
            return key;
        }
        if (key >= KEY_F1 && key <= KEY_F6 && aMenu[key - KEY_F1]) {
            return key;
        }
    }
}


// Dialog aText with aMenu. Result: the key, as waitMenuKey.
static UCHAR ask(const CHAR *aText, Menu aMenu) {
    viewDrawDialog(aText, aMenu, FALSE);
    return waitMenuKey(aMenu);
}


static const CHAR *errorText(UCHAR aStatus) {
    if (aStatus & FILE_ERR_NO_DEVICE)       return "no device";
    if (aStatus & FILE_ERR_ACCESS)          return "access error";
    if (aStatus & FILE_ERR_NO_MEDIA)        return "no media";
    if (aStatus & FILE_ERR_NOT_SUPPORTED)   return "unsupported";
    if (aStatus & FILE_ERR_FULL)            return "device full";
    if (aStatus & FILE_ERR_NOT_FOUND)       return "not found";
    return "error";
}


BOOL opsShowError(const CHAR *aName, const CHAR *aReason) {
    strcpy(text, aName);
    strcat(text, ": ");
    strcat(text, aReason);
    return ask(text, menuError) != KEY_BREAK;
}


// Appends aCount in decimal without leading blanks.
static void appendCount(UCHAR aCount) {
    strcat(text, sdkUlongToDecGrouped(name, aCount, aCount < 10 ? 1 : aCount < 100 ? 2 : 3, ','));
}


static UCHAR countMarked(const Pane *aPane) {
    UCHAR   row;
    UCHAR   marked = 0;

    for (row = 1; row <= aPane->count; row++) {
        if (paneEntry(aPane, row)->flags & ENTRY_MARKED) {
            marked++;
        }
    }
    return marked;
}


// The operations take the marked files, or the file under the cursor if none is marked.
static BOOL isTarget(const Pane *aPane, UCHAR aRow, BOOL aMarked) {
    return aMarked ? (paneEntry(aPane, aRow)->flags & ENTRY_MARKED) : aRow == aPane->cursor;
}


// "<aVerb>NAME.EXT<aTail>" for one target, "<aVerb>n files<aTail>" for more.
static void targetText(const Pane *aPane, UCHAR aMarked, const CHAR *aVerb, const CHAR *aTail) {
    UCHAR   row;

    strcpy(text, aVerb);
    if (aMarked > 1) {
        appendCount(aMarked);
        strcat(text, " files");
    } else {
        for (row = 1; !isTarget(aPane, row, aMarked); row++) {
        }
        strcat(text, sdkFcbNameToFilename(name, paneEntry(aPane, row)->name));
    }
    strcat(text, aTail);
}


UCHAR opsLoad(const Pane *aPane, CHAR *aCommand) {
    const BYTE  *entryName = paneEntry(aPane, aPane->cursor)->name;
    UCHAR       key;

    if (memcmp(entryName + FCB_NAME_SIZE, "BAS", FCB_EXT_SIZE) == 0) {
        strcpy(aCommand, "LOAD\"");
    } else if (memcmp(entryName + FCB_NAME_SIZE, "BIN", FCB_EXT_SIZE) == 0) {
        strcpy(aCommand, "BLOAD\"");
    } else {
        return KEY_F6;                  // no program: nothing, as ESC
    }
    strcat(aCommand, paneDeviceName[aPane->device]);
    strcat(aCommand, ":");
    strcat(aCommand, sdkFcbNameToFilename(name, entryName));
    strcat(aCommand, "\"?");               // the question is the command
    key = ask(aCommand, menuConfirm);
    if (key == KEY_F1) {
        aCommand[strlen(aCommand) - 1] = '\r';
    } else {
        aCommand[0] = 0;
    }
    return key;
}


BOOL opsDelete(Pane *aPane) {
    UCHAR   marked = countMarked(aPane);
    UCHAR   row;
    UCHAR   result = 0;
    BOOL    isProtected = FALSE;

    if (marked == 0 && aPane->cursor <= paneDirs(aPane)) {
        return TRUE;                    // nothing to delete, or a subdirectory
    }
    targetText(aPane, marked, "Delete ", "?");
    switch (ask(text, menuConfirm)) {
    case KEY_BREAK:
        return FALSE;
    case KEY_F6:
        return TRUE;                    // ESC
    }

    for (row = 1; row <= aPane->count; row++) {
        if (isTarget(aPane, row, marked)) {
            if (paneEntry(aPane, row)->flags & ENTRY_PROTECTED) {
                isProtected = TRUE;
                break;
            }
            paneFileFcb(aPane, row, fcb);
            result = DELETE_FILE(fcb);
            if (result) {
                break;
            }
        }
    }
    if (isProtected || result) {
        sdkFcbNameToFilename(name, paneEntry(aPane, row)->name);
    }
    paneReread(aPane);
    if (isProtected) {
        return opsShowError(name, "protected");
    }
    if (result) {
        return opsShowError(name, errorText(result));
    }
    return TRUE;
}


// Input line aPrompt + input, the field starts with input. ENTER confirms, BS deletes a
// character, CL clears, F6 cancels. Input in upper case. SHIFT switches the SHIFT symbol for the
// next key, KEYGET converts by it ('?' is SHIFT /). Result: KEY_ENTER, KEY_F6, KEY_BREAK.
static UCHAR askInput(const CHAR *aPrompt) {
    UCHAR   key;
    UCHAR   len;

    for (;;) {
        strcpy(text, aPrompt);
        strcat(text, input);
        viewDrawDialog(text, menuNameInput, TRUE);
        key = KEYGET();
        if (key == KEY_SHIFT) {
            SMBLSET(0, SMBLREAD(0) ^ SMBL0_SHIFT);
            continue;
        }
        SMBLSET(0, SMBLREAD(0) & ~SMBL0_SHIFT);
        len = strlen(input);
        switch (key) {
        case KEY_BREAK:
        case KEY_F6:
        case KEY_ENTER:
            return key;
        case KEY_BS:
            if (len > 0) {
                input[len - 1] = 0;
            }
            break;
        case KEY_CL:
            input[0] = 0;
            break;
        default:
            if (key > ' ' && key < 0x7F && len < NAME_INPUT_MAX) {
                if (key >= 'a' && key <= 'z') {
                    key -= 'a' - 'A';
                }
                input[len] = key;
                input[len + 1] = 0;
            }
        }
    }
}


// input with the device of aPane, and aTail behind it, into nameFcb. Result: TRUE if valid.
static BOOL inputToFcb(const Pane *aPane, const CHAR *aTail) {
    CHAR    path[LCD_COLUMNS + 1];

    strcpy(path, paneDeviceName[aPane->device]);
    strcat(path, ":");
    strcat(path, input);
    strcat(path, aTail);
    return sdkPathToFcb(nameFcb, path);
}


// The name input for REN, see askInput, starting with input. The FCB of the name for the device
// of aPane goes to nameFcb. Result: KEY_ENTER with a valid name in nameFcb, KEY_F6 for ESC or an
// invalid name (after its message), KEY_BREAK.
static UCHAR askName(const Pane *aPane) {
    UCHAR   key = askInput("New name: ");

    if (key == KEY_ENTER && (strpbrk(input, "?*") || !inputToFcb(aPane, ""))) {
        return opsShowError(input, "invalid name") ? KEY_F6 : KEY_BREAK;
    }
    return key;
}


// TRUE if the file of nameFcb exists. The directory entry goes to the record buffer, room is
// tight and the list is read again after each operation anyway.
static BOOL exists(void) {
    SET_DMA(paneRecordBuffer());
    return SEARCH_FIRST(nameFcb) == 0;
}


BOOL opsRename(Pane *aPane) {
    UCHAR   result;

    if (aPane->cursor <= paneDirs(aPane)) {
        return TRUE;                    // no file, or a subdirectory
    }
    sdkFcbNameToFilename(input, paneEntry(aPane, aPane->cursor)->name);
    switch (askName(aPane)) {
    case KEY_BREAK:
        return FALSE;
    case KEY_F6:
        return TRUE;                    // ESC
    }
    if (exists()) {
        return opsShowError(input, "exists");
    }

    paneFileFcb(aPane, aPane->cursor, fcb);
    memcpy(fcb + FCB_NEW_NAME, nameFcb + FCB_FNAM, ENTRY_NAME_SIZE);
    result = RENAME_FILE(fcb);
    paneReread(aPane);
    if (result) {
        return opsShowError(input, errorText(result));
    }
    return TRUE;
}


// Copies the file in row aRow of aSource to the file of nameFcb, record by record. CLOSE cuts the
// last record to FCB_FBP bytes, so the copy gets the exact size. An incomplete target is deleted.
// Result: 0, FILE_ERR_ bits, or COPY_STOP for BREAK.
static UCHAR copyFile(const Pane *aSource, UCHAR aRow) {
    ULONG32 size;
    ULONG32 done;
    UCHAR   result;
    BOOL    stopped = FALSE;
    BYTE    *dirent = paneRecordBuffer();       // before the records take it

    result = paneReadDirent(aSource, aRow, dirent);
    if (result) {
        return result;
    }
    size = *(ULONG32 *)(dirent + DIRENT_FILESIZE);
    paneFileFcb(aSource, aRow, fcb);
    result = OPEN_FILE(fcb);
    if (result) {
        return result;
    }
    result = CREATE_FILE(nameFcb);
    if (result) {
        CLOSE_FILE(fcb);
        return result;
    }
    SET_DMA(paneRecordBuffer());
    for (done = 0; done < size && !result; done += FILE_RECORD_SIZE) {
        result = SEQUENTIAL_RD(fcb);
        if (!result) {
            result = SEQUENTIAL_WR(nameFcb);
        }
        if (BREAKCHK()) {
            stopped = TRUE;
            break;
        }
    }
    if (!result && !stopped) {
        nameFcb[FCB_FBP] = (BYTE)size;  // bytes in the last record, 0 = full
    }
    CLOSE_FILE(fcb);
    if (!CLOSE_FILE(nameFcb) && !result && !stopped) {
        return 0;
    }
    DELETE_FILE(nameFcb);
    if (stopped) {
        sdkWaitKeyRelease();            // BREAK must not end the program
        return COPY_STOP;
    }
    return result ? result : FILE_ERR_OTHER;
}


// Copies the file in row aRow of aSource to aTarget under its name, question if the target exists
// "Replace NAME.EXT?", progress "n/m NAME.EXT". *aOverwriteAll from ALL. Result: COPY_...
static UCHAR copyOne(const Pane *aSource, UCHAR aRow, const Pane *aTarget, UCHAR aNumber,
                     UCHAR aTotal, BOOL *aOverwriteAll) {
    const BYTE  *sourceName = paneEntry(aSource, aRow)->name;
    UCHAR       result;

    sdkFcbNameToFilename(input, sourceName);
    paneNameFcb(aTarget, sourceName, nameFcb);     // the panes show different devices

    if (!*aOverwriteAll && exists()) {
        strcpy(text, "Replace ");
        strcat(text, input);
        strcat(text, "?");
        switch (ask(text, menuTargetExists)) {
        case KEY_BREAK:
            return COPY_END;
        case KEY_F2:
            return COPY_SKIP;           // NO
        case KEY_F3:
            *aOverwriteAll = TRUE;      // ALL
            break;
        case KEY_F6:
            return COPY_STOP;           // ESC
        }
    }

    text[0] = 0;
    appendCount(aNumber);
    strcat(text, "/");
    appendCount(aTotal);
    strcat(text, " ");
    strcat(text, input);
    viewDrawProgress(text);
    result = copyFile(aSource, aRow);
    if (result == COPY_STOP) {
        return COPY_STOP;
    }
    if (result) {
        return opsShowError(input, errorText(result)) ? COPY_STOP : COPY_END;
    }
    return COPY_DONE;
}


BOOL opsCopy(Pane *aSource, Pane *aTarget) {
    UCHAR   marked = countMarked(aSource);
    UCHAR   total = marked ? marked : 1;
    UCHAR   number = 0;
    UCHAR   row;
    UCHAR   result = COPY_DONE;
    BOOL    overwriteAll = FALSE;

    if (marked == 0 && aSource->cursor <= paneDirs(aSource)) {
        return TRUE;                    // nothing to copy, or a subdirectory
    }
    if (aTarget->device == DEVICE_NONE || aTarget->status) {
        return opsShowError("Copy", "no target device");
    }
    targetText(aSource, marked, "Copy ", " to ");
    strcat(text, paneDeviceName[aTarget->device]);
    strcat(text, ":?");
    switch (ask(text, menuConfirm)) {
    case KEY_BREAK:
        return FALSE;
    case KEY_F6:
        return TRUE;                    // ESC
    }

    for (row = 1; row <= aSource->count && result != COPY_STOP && result != COPY_END; row++) {
        if (isTarget(aSource, row, marked)) {
            result = copyOne(aSource, row, aTarget, ++number, total, &overwriteAll);
            if (result <= COPY_SKIP) {
                // copied or NO: decided for this file. Errors and stops keep the mark for a retry.
                paneEntry(aSource, row)->flags &= ~ENTRY_MARKED;
            }
        }
    }
    paneReread(aTarget);
    return result != COPY_END;
}


#ifdef FEATURE_FILTER
BOOL opsFilter(Pane *aPane) {
    if (aPane->device == DEVICE_NONE) {
        return TRUE;
    }
    strcpy(input, aPane->filter);
    switch (askInput("Filter: ")) {
    case KEY_BREAK:
        return FALSE;
    case KEY_F6:
        return TRUE;                    // ESC
    }
    if (input[0]) {
        // without a dot every extension: TEST* is TEST*.*
        if (!inputToFcb(aPane, strchr(input, '.') ? "" : ".*")) {
            return opsShowError(input, "invalid name");
        }
        memcpy(aPane->mask, nameFcb + FCB_FNAM, ENTRY_NAME_SIZE);
    }
    strcpy(aPane->filter, input);
    paneRead(aPane);
    return TRUE;
}
#endif
