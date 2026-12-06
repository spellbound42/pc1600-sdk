/*-------------------------------------------------------------------------
;  FB - file browser for the PC-1600, sample application of the PC-1600 SDK
;  (c) spellbound
;
;  Two panes with the files of S2, S3 or X. Start with CALL &C0C5,
;  end with BREAK.
--------------------------------------------------------------------------*/

#include <string.h>
#include "PC1600.h"
#include "pane.h"
#include "view.h"
#include "menu.h"
#include "ops.h"

static Pane     panes[2];
static CHAR     loadCommand[OPS_LOAD_SIZE];     // for BASIC after the end, empty = none
static UCHAR    active;
static BOOL     zoom;           // zoom view of the active pane


// Right pane at start: the first present device of S3, X, else none.
static void chooseStartDevice(Pane *aPane) {
    UCHAR   device;

    for (device = DEVICE_S3; device <= DEVICE_X; device++) {
        aPane->device = device;
        if (!(paneRead(aPane) & FILE_ERR_NO_DEVICE)) {
            return;
        }
    }
    aPane->device = DEVICE_NONE;
    paneRead(aPane);
}


// DEV: the next device of aPane in the order none, S2, S3, X, skipping missing ones and the device
// of the other pane aOther.
static void nextDevice(Pane *aPane, const Pane *aOther) {
#ifdef FEATURE_FILTER
    aPane->filter[0] = 0;           // the filter belongs to the device
#endif
    do {
        aPane->device = (aPane->device + 1) & (DEVICE_COUNT - 1);     // % would cost a division of int
    } while (aPane->device != DEVICE_NONE
             && (aPane->device == aOther->device || (paneRead(aPane) & FILE_ERR_NO_DEVICE)));
    if (aPane->device == DEVICE_NONE) {
        paneRead(aPane);
    }
}


// Scrolls aPane so that the cursor row is shown, and the row "<truncated>" behind the last file.
static void showCursor(Pane *aPane) {
    UCHAR   shown = aPane->cursor ? aPane->cursor : 1;
    UCHAR   lastShown = shown;
    UCHAR   lines = viewListLines();

    if (aPane->truncated && aPane->cursor == aPane->count) {
        lastShown++;
    }
    if (shown < aPane->top) {
        aPane->top = shown;
    } else if (lastShown >= aPane->top + lines) {
        aPane->top = lastShown - lines + 1;
    }
}


// The cursor moves between the first and the last file. "<truncated>" is shown, not selectable.
static void moveCursor(Pane *aPane, BOOL aDown) {
    if (aDown) {
        if (aPane->cursor < aPane->count) {
            aPane->cursor++;
        }
    } else if (aPane->cursor > 1) {
        aPane->cursor--;
    }
    showCursor(aPane);
}


// A letter or digit: the cursor goes to the next entry whose name starts with it, from the row
// after the cursor round to the cursor row. No match: a short beep of about 1.2 kHz and 50 ms.
static void jumpTo(Pane *aPane, CHAR aKey) {
    UCHAR   row = aPane->cursor;
    UCHAR   n;

    for (n = aPane->count; n; n--) {
        row = row < aPane->count ? row + 1 : 1;
        if (paneEntry(aPane, row)->name[0] == aKey) {
            aPane->cursor = row;
            showCursor(aPane);
            return;
        }
    }
    SOUT(40, 60);
}


// SPACE: toggles the mark of the file under the cursor, then the cursor moves down.
// Nothing without a file.
static void toggleMark(Pane *aPane) {
    if (aPane->cursor > paneDirs(aPane)) {     // subdirectories cannot be marked
        paneEntry(aPane, aPane->cursor)->flags ^= ENTRY_MARKED;
        moveCursor(aPane, TRUE);
    }
}


// ALL: marks all files, or unmarks them if all are marked. Not the subdirectories.
static void markAll(Pane *aPane) {
    UCHAR   i;
    BOOL    allMarked = TRUE;

    for (i = paneDirs(aPane); i < aPane->count; i++) {
        if (!(paneEntry(aPane, i + 1)->flags & ENTRY_MARKED)) {
            allMarked = FALSE;
        }
    }
    for (i = paneDirs(aPane); i < aPane->count; i++) {
        if (allMarked) {
            paneEntry(aPane, i + 1)->flags &= ~ENTRY_MARKED;
        } else {
            paneEntry(aPane, i + 1)->flags |= ENTRY_MARKED;
        }
    }
}


#ifdef FEATURE_DIRS
// ENTER or + on a subdirectory: change into it. - in a subdirectory: go up, / there: go to
// the root. A failing CDIR shows an error, the list is read again in any case.
// Result: FALSE = BREAK.
static BOOL changeDir(Pane *aPane, UCHAR aKey) {
    CHAR        name[FILENAME83_SIZE];
    const CHAR  *path = "..";

    if (aKey == KEY_MINUS || aKey == KEY_DIV) {
        if (!paneInSubdir(aPane)) {
            return TRUE;                // also / in the root: nothing to do
        }
        if (aKey == KEY_DIV) {
            path = "/";
        }
    } else if (aPane->cursor == 0 || aPane->cursor > paneDirs(aPane)) {
        return TRUE;                    // no subdirectory
    } else {
        path = sdkFcbNameToFilename(name, paneEntry(aPane, aPane->cursor)->name);
    }
    return paneChangeDir(aPane, path) || opsShowError(path, "no directory");
}
#endif


void main(void) {
    UCHAR   key;

    sdkWaitKeyRelease();            // ENTER of the CALL
    sdkClearScreen();

    paneInit(panes);
    panes[0].device = DEVICE_S2;
    paneRead(&panes[0]);
    chooseStartDevice(&panes[1]);
    active = 0;

    for (;;) {
        if (zoom) {
            viewDrawZoom(&panes[active], menuBrowse);
        } else {
            viewDrawSplit(&panes[0], &panes[1], active, menuBrowse);
        }
        key = KEYGET();
        if (key == KEY_BREAK) {
            break;
        }
        switch (key) {
        case KEY_UP:
        case KEY_DOWN:
            moveCursor(&panes[active], key == KEY_DOWN);
            break;
        case KEY_LEFT:
        case KEY_RIGHT:
            if (!zoom) {
                active = key == KEY_RIGHT;
            }
            break;
        case KEY_MODE:
            zoom = !zoom;           // split view, zoom view
            break;
        case KEY_SPACE:
            toggleMark(&panes[active]);
            break;
        case KEY_F1:
            if (!opsCopy(&panes[active], &panes[1 - active])) {
                goto end;
            }
            break;
        case KEY_F2:
            if (!opsDelete(&panes[active])) {
                goto end;
            }
            break;
        case KEY_F3:
            if (!opsRename(&panes[active])) {
                goto end;
            }
            break;
        case KEY_F4:
            nextDevice(&panes[active], &panes[1 - active]);
            break;
        case KEY_F5:
            markAll(&panes[active]);
            break;
        case KEY_ENTER:
            if (panes[active].cursor > paneDirs(&panes[active])) {
                if (opsLoad(&panes[active], loadCommand) != KEY_F6) {
                    goto end;           // YES: load after the end. BREAK
                }
                break;
            }
#ifdef FEATURE_DIRS
            // a subdirectory
        case KEY_PLUS:
        case KEY_MINUS:
        case KEY_DIV:
            if (!changeDir(&panes[active], key)) {
                goto end;
            }
#endif
            break;
#ifdef FEATURE_FILTER
        case KEY_F6:
            if (!opsFilter(&panes[active])) {
                goto end;
            }
            break;
#endif
        case KEY_MULT:
            // refresh, e.g. after a change of the medium
            if (panes[active].device >= DEVICE_S3) {
                paneRead(&panes[active]);
            }
            break;
        case KEY_UPDN:
            viewHeaderHidden = !viewHeaderHidden;
            goto showCursors;
        case KEY_RCL:
            viewMenuHidden = !viewMenuHidden;
        showCursors:
            showCursor(&panes[0]);
            showCursor(&panes[1]);
            break;
        default:
            if ((key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9')) {
                jumpTo(&panes[active], key);
            }
            break;
        }
    }

end:
    CRSRSTAT(CRSR_OFF);
    sdkClearScreen();
    sdkWaitKeyRelease();            // BREAK must not reach BASIC
    if (loadCommand[0]) {
        // BASIC reads it as typed input. Last: sdkWaitKeyRelease clears the key buffer
        KBUFSET(strlen(loadCommand), (const BYTE *)loadCommand);
    }
}
