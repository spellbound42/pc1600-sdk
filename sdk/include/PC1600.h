/*-------------------------------------------------------------------------
;  PC-1600 SDK: includes the complete API
;  (c) spellbound
;
;  ROM layer: official API only. TR and [SH] entries of the jump table, ports
;  and system RAM addresses. Wrappers carry the name of the ROM routine and
;  use the SDCC default calling convention sdcccall(1).
;  Util layer: plain C on top of the ROM layer, named sdk plus CamelCase. Nothing
;  the ROM already does, unless a measurement shows a needed gain in speed.
--------------------------------------------------------------------------*/

#ifndef __PC1600_included
#define __PC1600_included

#include "types.h"

// ROM layer
#include "rom/entry.h"
#include "rom/sysram.h"
#include "rom/ports.h"
#include "rom/keys.h"
#include "rom/memmap.h"
#include "rom/display.h"
#include "rom/graphics.h"
#include "rom/keyboard.h"
#include "rom/memory.h"
#include "rom/file.h"
#include "rom/ramdisk.h"
#include "rom/timer.h"
#include "rom/beep.h"
#include "rom/serial.h"
#include "rom/bankcall.h"
#include "rom/power.h"

// util layer
#include "util/console.h"
#include "util/input.h"
#include "util/system.h"
#include "util/memory.h"
#include "util/file.h"
#include "util/format.h"
#include "util/lcd.h"
#include "util/timer.h"

#endif
