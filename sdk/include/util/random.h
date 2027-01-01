/*-------------------------------------------------------------------------
;  util layer: random numbers
;  (c) spellbound
;
;  The numbers follow from a seed: the same seed gives the same numbers, e.g. for
;  a level that always looks alike. For numbers that differ from start to start,
;  take the seed from something that does, such as sdkTicks after a key of the user.
;
;  Good enough for games, not for more. State in the SDK, not reentrant.
--------------------------------------------------------------------------*/

#ifndef __sdk_util_random_included
#define __sdk_util_random_included

#include "../types.h"

// The numbers begin anew. Any seed will do, 0 counts as 1. Without a call it is 1.
void sdkSetRandomSeed(USHORT16 aSeed);

// The next number, 0-255, all about equally often. They repeat after 65535 numbers.
// For fewer take some of the bits: sdkRandomByte() & 15.
UCHAR sdkRandomByte(void);

#endif
