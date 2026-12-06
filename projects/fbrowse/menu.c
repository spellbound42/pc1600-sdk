/*-------------------------------------------------------------------------
;  fbrowse: function key tables per state
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "menu.h"

#ifdef FEATURE_FILTER
Menu menuBrowse       = { "CPY", "DEL", "REN", "DEV", "ALL", "FLT" };   // split view, zoom view
#else
Menu menuBrowse       = { "CPY", "DEL", "REN", "DEV", "ALL", NULL  };
#endif
Menu menuTargetExists = { "YES", "NO",  "ALL", NULL,  NULL,  "ESC" };
Menu menuConfirm      = { "YES", NULL,  NULL,  NULL,  NULL,  "ESC" };
Menu menuNameInput    = { NULL,  NULL,  NULL,  NULL,  NULL,  "ESC" };
Menu menuError        = { "OK",  NULL,  NULL,  NULL,  NULL,  NULL  };
