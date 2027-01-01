/*-------------------------------------------------------------------------
;  engine2d layer, building block: how the speed of an object changes
;  (c) spellbound
;
;  Called from an act of the game, or from gameUpdate:
;
;    static void fly(Object *aShip) {
;        if (sdkControlsHeld & CTL_UP) {
;            sdkAccelerateObject(aShip, heading, 4);     // thrust
;        }
;        sdkApplyFriction(aShip, 4, 0);
;    }
;
;  The heading 4 (down) makes gravity.
--------------------------------------------------------------------------*/

#ifndef __sdk_engine2d_motion_included
#define __sdk_engine2d_motion_included

#include "engine.h"

// Adds to the speed in the direction of the heading, 0-15. aAmount 8 adds what sdkSetObjectSpeed sets for a speed
// of 1, about half a dot per frame. Negative = backwards. There is no highest speed, friction makes one.
void sdkAccelerateObject(Object *aObject, UCHAR aHeading, SHORT8 aAmount);

// Takes 1/2^aFriction of the speed, 1-15, and 1/256 dot: the faster, the more, and never beyond a standstill. If it is
// slower than aRest / 256 dots per frame in both directions, it stops. 0 = it rolls out to the end.
void sdkApplyFriction(Object *aObject, USHORT8 aFriction, USHORT8 aRest);

// TRUE: no object of the group has a speed. Also for an empty group.
BOOL sdkIsGroupAtRest(UCHAR aGroup);

#endif
