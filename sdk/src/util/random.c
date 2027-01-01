/*-------------------------------------------------------------------------
;  util layer: random numbers
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"

// State of the generator, shared by both functions. Never 0, it would stay 0.
extern USHORT16 _sdkRandomSeed;


#ifdef L__sdkRandomSeed
USHORT16 _sdkRandomSeed = 1;
#endif


#ifdef L_sdkSetRandomSeed
void sdkSetRandomSeed(USHORT16 aSeed) {
    _sdkRandomSeed = aSeed ? aSeed : 1;
}
#endif


#ifdef L_sdkRandomByte
// Xorshift: the state runs through all values but 0, from any start.
UCHAR sdkRandomByte(void) {
    _sdkRandomSeed ^= _sdkRandomSeed << 7;
    _sdkRandomSeed ^= _sdkRandomSeed >> 9;
    _sdkRandomSeed ^= _sdkRandomSeed << 8;
    return (UCHAR)(_sdkRandomSeed >> 8);
}
#endif
