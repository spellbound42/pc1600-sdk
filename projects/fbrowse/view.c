/*-------------------------------------------------------------------------
;  fbrowse: screen output
;  (c) spellbound
;
;  Every line is built in full, with its inverted ranges, and compared with a shadow of the
;  LCD. Only lines that differ are written: the ROM output of a line costs about 40 ms, a
;  cursor move that changes no line costs next to nothing.
--------------------------------------------------------------------------*/

#include <string.h>
#include "view.h"

#define PANE_WIDTH      12
#define LEFT_X          0
#define SEPARATOR_X     12
#define RIGHT_X         13
#define RIGHT_WIDTH     (LCD_COLUMNS - RIGHT_X)     // header line: inverted up to the edge
#define MENU_Y          3
#define DIALOG_Y        2
#define COUNT_X         3       // header line: "S2: 11 Files", "S3:128 Files"
#define COUNT_WIDTH     3       // up to 128 entries
#define STATE_X         4       // header line: "S2: no media"

// Zoom level 1
#define PROTECT_X       13      // 'P'
#define SIZE_X          15      // size in columns 15-25
#define SIZE_WIDTH      11
#define FREE_X          13      // header line: free KB in columns 13-19, "K free" behind
#define FREE_WIDTH      7
#define FREE_TEXT_X     20
#define DIR_X           21      // "<DIR>" instead of a size, right aligned
#define PATH_WIDTH      17      // header line of S3: the path in columns 0-16
#define PATH_CUT        "S3:.." // the path cut at the front
#define ZOOM_COUNT_X    17      // header line of S3: " 12 Files" in columns 17-25
#define NAME_DOT_X      8       // '.' of the 8.3 form, '/' for a subdirectory

#define RANGES          2       // inverted ranges per line
#define FULL_BLOCK      0xDB    // all dots set (IBM character set, SH 10): blank when inverted

typedef struct {
    CHAR    text[LCD_COLUMNS];
    UCHAR   from[RANGES];       // first column of an inverted range
    UCHAR   count[RANGES];      // its length, 0 = none
} Line;

BOOL viewHeaderHidden;          // 0 at the start: shown
BOOL viewMenuHidden;

static Line shown[LCD_LINES];   // what the LCD shows, all 0 at the start: every line differs
static Line line;               // the line being built
static CHAR text[FILENAME83_SIZE];

static CHAR sizeText[DEC_SIZE(SIZE_WIDTH)];


// Copies aText to aDest in line.text, cut at the end of the line.
static void putText(CHAR *aDest, const CHAR *aText) {
    while (*aText && aDest < line.text + LCD_COLUMNS) {
        *aDest++ = *aText++;
    }
}


static void clearLine(void) {
    memset(&line, 0, sizeof(line));
    memset(line.text, ' ', LCD_COLUMNS);
}


static void invert(UCHAR aFrom, UCHAR aCount) {
    UCHAR   i = line.count[0] ? 1 : 0;

    line.from[i] = aFrom;
    line.count[i] = aCount;
}


// Writes line to LCD line aY if it differs from what is shown there.
static void flushLine(UCHAR aY) {
    CHAR    out[LCD_COLUMNS + 1];
    UCHAR   i;

    if (memcmp(&line, &shown[aY], sizeof(line)) == 0) {
        return;
    }
    memcpy(&shown[aY], &line, sizeof(line));
    memcpy(out, line.text, LCD_COLUMNS);
    out[LCD_COLUMNS] = 0;
    CRSRSET(0, aY);                     // no erase: the line is written in full
    PRTASTR(STR_TERM, (const BYTE *)out);
    for (i = 0; i < RANGES; i++) {
        if (line.count[i]) {
            RVSCHR(line.from[i], aY, line.count[i]);
        }
    }
}


static void setCursor(UCHAR aX, UCHAR aY) {
    CRSRSET(aX, aY);
    CRSRSTAT(CRSR_SQUARE);
}


// Header of a pane: "S2: 11 Files", or the state of the device. The files only, without the
// subdirectories. A filter shows as '*' between count and text, "S2:  3*Files".
static void putDeviceEntry(CHAR *aDest, const Pane *aPane) {
    if (aPane->device == DEVICE_NONE) {
        putText(aDest, "<no device>");
        return;
    }
    putText(aDest, paneDeviceName[aPane->device]);
    putText(aDest + strlen(paneDeviceName[aPane->device]), ":");
    if (aPane->status & FILE_ERR_NO_DEVICE) {
        putText(aDest + STATE_X, "absent");
    } else if (aPane->status & FILE_ERR_NO_MEDIA) {
        putText(aDest + STATE_X, "no media");
    } else if (aPane->status) {
        putText(aDest + STATE_X, "error");
    } else {
        putText(aDest + COUNT_X, sdkUlongToDecGrouped(text, aPane->count - paneDirs(aPane), COUNT_WIDTH, ','));
        putText(aDest + COUNT_X + COUNT_WIDTH, aPane->count - paneDirs(aPane) == 1 ? " File" : " Files");
#ifdef FEATURE_FILTER
        if (aPane->filter[0]) {
            aDest[COUNT_X + COUNT_WIDTH] = '*';     // active filter
        }
#endif
    }
}


// Row aRow (from 1) of aPane into aDest, PANE_WIDTH columns. Pseudo rows in angle brackets:
// behind the last file of a truncated list "<truncated>", a device read without error and
// without files "<no files>", an empty pane the key that chooses a device. Nothing past that.
static void putRow(CHAR *aDest, const Pane *aPane, UCHAR aRow) {
    if (aRow <= aPane->count) {
        putText(aDest, sdkFcbNameTo83(text, paneEntry(aPane, aRow)->name));
#ifdef FEATURE_DIRS
        if (aRow <= paneDirs(aPane)) {
            aDest[NAME_DOT_X] = '/';    // GAMES   /DIR: the full name stays visible
        }
#endif
    } else if (aRow == aPane->count + 1) {
        if (aPane->truncated) {
            putText(aDest, "<truncated>");
        } else if (aPane->device == DEVICE_NONE) {
            putText(aDest, "<F4: DEV>");
        } else if (aPane->count == 0 && aPane->status == 0) {
            putText(aDest, "<no files>");
        }
    }
}


// Inverts a marked name.
static void invertMark(const Pane *aPane, UCHAR aRow, UCHAR aX) {
    if (aRow <= aPane->count && (paneEntry(aPane, aRow)->flags & ENTRY_MARKED)) {
        invert(aX, PANE_WIDTH);
    }
}


// First line of the list: 1 below the header line, else 0.
#define listY()     (viewHeaderHidden ? 0 : 1)


// The cursor on the first character of the row of the cursor, the first row if there is no file.
static void setListCursor(UCHAR aX, const Pane *aPane) {
    setCursor(aX, listY() + (aPane->cursor ? aPane->cursor : 1) - aPane->top);
}


// Menu line: the labels inverted, the blanks between them not. The line is inverted in one go,
// so everything but a label is a full block, which shows as a blank.
static void drawMenu(Menu aMenu) {
    UCHAR   k;

    clearLine();
    memset(line.text, FULL_BLOCK, LCD_COLUMNS);
    for (k = 0; k < MENU_KEYS; k++) {
        if (aMenu[k]) {
            memset(line.text + 1 + 4 * k, ' ', MENU_LABEL_LEN);
            putText(line.text + 1 + 4 * k, aMenu[k]);
        }
    }
    invert(0, LCD_COLUMNS);
    flushLine(MENU_Y);
}


// Header line of zoom level 1: count and free space in KB, "n/a" if the device cannot tell.
// FBD: S3 shows its path instead, cut at the front, and the count behind it. A filter
// takes the place of the free space or the count, at the right edge.
static void putZoomDeviceEntry(const Pane *aPane) {
#ifdef FEATURE_DIRS
    UCHAR   len = strlen(panePath);
    UCHAR   width = PATH_WIDTH;
#endif
#ifdef FEATURE_FILTER
    UCHAR   filterLen = strlen(aPane->filter);

    if (filterLen && aPane->device != DEVICE_NONE && aPane->status == 0) {
        width = LCD_COLUMNS - filterLen;
        putText(line.text + width, aPane->filter);  // SDCC 4.2.0: line.text + 26 - filterLen loses the high byte
        width--;
    }
#endif
#ifdef FEATURE_DIRS
    if (aPane->device == DEVICE_S3 && aPane->status == 0 && len) {
#ifdef FEATURE_FILTER
        if (!filterLen) {
#endif
            putDeviceEntry(line.text + ZOOM_COUNT_X - COUNT_X, aPane);     // the count at ZOOM_COUNT_X
            memset(line.text + ZOOM_COUNT_X - COUNT_X, ' ', COUNT_X);
#ifdef FEATURE_FILTER
        }
#endif
        if (len > width) {
            putText(line.text, PATH_CUT);
            putText(line.text + sizeof(PATH_CUT) - 1, panePath + len - (width - sizeof(PATH_CUT) + 1));
        } else {
            putText(line.text, panePath);
        }
        return;
    }
#endif
    putDeviceEntry(line.text, aPane);
    if (aPane->device == DEVICE_NONE || aPane->status) {
        return;
    }
#ifdef FEATURE_FILTER
    if (filterLen) {
        return;
    }
#endif
    if (aPane->freeStatus) {
        putText(line.text + FREE_X, "    n/a");
    } else {
        putText(line.text + FREE_X, sdkUlongToDecGrouped(text, aPane->freeBytes >> 10, FREE_WIDTH, ','));
        line.text[FREE_TEXT_X] = 'K';
    }
    putText(line.text + FREE_TEXT_X + 1, " free");
}


// Draws the header line, the list and the menu line. aRight NULL: zoom level 1 of aLeft, sizes
// from paneSizes: one pass over the directory when zoom level 1 opens or the list changed, none
// while scrolling (a SEARCH per row is slow on the MEP). aActive: the pane with the cursor.
static void drawScreen(const Pane *aLeft, const Pane *aRight, const Pane *aActive, Menu aMenu) {
    const ULONG32   *size = aRight ? NULL : paneSizes(aLeft);
    UCHAR           y;
    UCHAR           i = 0;
    UCHAR           row;

    if (!viewHeaderHidden) {
        clearLine();
        if (aRight) {
            putDeviceEntry(line.text + LEFT_X, aLeft);
            line.text[SEPARATOR_X] = '|';
            putDeviceEntry(line.text + RIGHT_X, aRight);
            invert(LEFT_X, PANE_WIDTH);
            invert(RIGHT_X, RIGHT_WIDTH);
        } else {
            putZoomDeviceEntry(aLeft);
            invert(LEFT_X, LCD_COLUMNS);
        }
        flushLine(0);
    }
    for (y = listY(); y < listY() + viewListLines(); y++, i++) {
        clearLine();
        row = aLeft->top + i;
        putRow(line.text + LEFT_X, aLeft, row);
        invertMark(aLeft, row, LEFT_X);
        if (aRight) {
            line.text[SEPARATOR_X] = '|';
            row = aRight->top + i;
            putRow(line.text + RIGHT_X, aRight, row);
            invertMark(aRight, row, RIGHT_X);
#ifdef FEATURE_DIRS
        } else if (row <= paneDirs(aLeft)) {
            putText(line.text + DIR_X, "<DIR>");
#endif
        } else if (row <= aLeft->count) {
            if (paneEntry(aLeft, row)->flags & ENTRY_PROTECTED) {
                line.text[PROTECT_X] = 'P';
            }
            if (size[row - 1] != PANE_SIZE_UNKNOWN) {
                putText(line.text + SIZE_X, sdkUlongToDecGrouped(sizeText, size[row - 1],
                                                                 SIZE_WIDTH, ','));
            }
        }
        flushLine(y);
    }
    if (!viewMenuHidden) {
        drawMenu(aMenu);
    }
    setListCursor(aActive == aRight ? RIGHT_X : LEFT_X, aActive);
}


void viewDrawSplit(const Pane *aLeft, const Pane *aRight, UCHAR aActive, Menu aMenu) {
    drawScreen(aLeft, aRight, aActive ? aRight : aLeft, aMenu);
}


void viewDrawZoom1(const Pane *aPane, Menu aMenu) {
    drawScreen(aPane, NULL, aPane, aMenu);
}


void viewDrawDialog(const CHAR *aText, Menu aMenu, BOOL aCursor) {
    clearLine();
    putText(line.text, aText);
    flushLine(DIALOG_Y);
    drawMenu(aMenu);
    if (aCursor) {
        setCursor(strlen(aText), DIALOG_Y);
    } else {
        CRSRSTAT(CRSR_OFF);
    }
}


void viewDrawProgress(const CHAR *aText) {
    clearLine();
    putText(line.text, aText);
    flushLine(MENU_Y);
    CRSRSTAT(CRSR_OFF);
}
