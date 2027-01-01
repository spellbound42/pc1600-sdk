/*-------------------------------------------------------------------------
;  The moon station, where every level starts and ends
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __station_included
#define __station_included

#include "PC1600.h"

#define STATION_W   72

// Three bytes per column, b0 = top: screen rows 8-15, 16-23 and 24-25
extern const BYTE station[STATION_W][3];

#endif
