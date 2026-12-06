/*-------------------------------------------------------------------------
;  fbrowse: screen output
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __fbrowse_view_included
#define __fbrowse_view_included

#include "pane.h"
#include "menu.h"

// The header line (line 0) and the menu line (line 3) are hidden. UP/DN and RCL toggle
// them, both shown at the start. A dialog shows the menu line in any case.
extern BOOL viewHeaderHidden;
extern BOOL viewMenuHidden;

// Lines of the list: 2 to 4.
#define viewListLines()     (LCD_LINES - 2 + viewHeaderHidden + viewMenuHidden)

// Draws the split view with the menu line, the cursor in pane aActive (0 left, 1 right).
void viewDrawSplit(const Pane *aLeft, const Pane *aRight, UCHAR aActive, Menu aMenu);

// Draws the zoom view of aPane: name, protect, size, free space in the header line.
void viewDrawZoom(const Pane *aPane, Menu aMenu);

// Dialog: aText in the line above the menu line, the menu line from aMenu. The list above stays.
// With aCursor the cursor stands behind aText (name input), else it is off.
void viewDrawDialog(const CHAR *aText, Menu aMenu, BOOL aCursor);

// Copy progress in the bottom line, cursor off.
void viewDrawProgress(const CHAR *aText);

#endif
