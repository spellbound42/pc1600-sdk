/*-------------------------------------------------------------------------
;  game layer: the end of a frame
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"


#ifdef L_sdkFinishFrame
void sdkFinishFrame(UCHAR aTicks) {
    sdkPollControlsFull();                  // a short press between drawing and sound counts as well
    sdkPlaySoundFrame();
    do {
        sdkPollControlsFull();
    } while (sdkReadFrameTicks() < aTicks);
    sdkStartFrame();
}
#endif
