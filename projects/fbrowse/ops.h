/*-------------------------------------------------------------------------
;  fbrowse: file operations with their dialogs
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __fbrowse_ops_included
#define __fbrowse_ops_included

#include "pane.h"

// Result of an operation: FALSE = BREAK was pressed, the program ends.
// All operations read the list again when they changed it.

// Error message "aName: aReason" with OK on F1. FALSE = BREAK.
BOOL opsShowError(const CHAR *aName, const CHAR *aReason);

#define OPS_LOAD_SIZE   24      // BLOAD"S3:NAME.EXT"? or CR, &00

// ENTER on a file: the BASIC command into aCommand (OPS_LOAD_SIZE), LOAD"S3:NAME.BAS" for .BAS,
// BLOAD for .BIN, shown with '?' as the question. The extension decides, not the file header. On YES it ends with CR, else aCommand
// is empty. Other extensions: nothing, no question. Result: KEY_F1 for YES, KEY_F6 for ESC or
// nothing, KEY_BREAK.
UCHAR opsLoad(const Pane *aPane, CHAR *aCommand);

// DEL: the marked files, or the file under the cursor, after one confirmation.
BOOL opsDelete(Pane *aPane);

// REN: the file under the cursor, new name from the name input.
BOOL opsRename(Pane *aPane);

#ifdef FEATURE_FILTER
// FLT: the mask of aPane from the input, which starts with the current one: ? one character,
// * the rest of the name or the extension, without a dot any extension. Empty = no filter. The
// subdirectories are not filtered. The list is read again, the marks are lost.
BOOL opsFilter(Pane *aPane);
#endif

// CPY: the marked files, or the file under the cursor, from aSource to the device of aTarget
// BREAK during the copy only stops the copy.
BOOL opsCopy(Pane *aSource, Pane *aTarget);

#endif
