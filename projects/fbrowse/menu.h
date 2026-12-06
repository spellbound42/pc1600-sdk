/*-------------------------------------------------------------------------
;  fbrowse: function key tables per state
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __fbrowse_menu_included
#define __fbrowse_menu_included

#include "PC1600.h"

#define MENU_KEYS       6       // F1-F6
#define MENU_LABEL_LEN  3

// One label per key, NULL = no function in this state
typedef const CHAR * const Menu[MENU_KEYS];

extern Menu menuBrowse;
extern Menu menuTargetExists;
extern Menu menuConfirm;
extern Menu menuNameInput;
extern Menu menuError;

#endif
