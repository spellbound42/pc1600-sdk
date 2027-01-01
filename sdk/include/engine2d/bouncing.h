/*-------------------------------------------------------------------------
;  engine2d layer, building block: balls that bounce off each other and off the edges of an area
;  (c) spellbound
;
;    static const ObjectType ballType = {..., .width = 5, .height = 5, .flags = OBJECT_SELF_MOVING};
;    static const Bouncing table = {.left = 1, .top = 1, .right = 148, .bottom = 30, .loss = 3, .steps = 8};
;
;  and in gameUpdate:
;    sdkMoveBouncing(BALLS, &table);
;
;  It moves the objects of the group by their speed, the engine does not. The objects are round, all of the same size,
;  width = height, up to 11 dots, and of the same weight. An OBJECT_SAFE bounces off the edges only.
;
;  Limits: 16 objects in the group, 15 dots per frame, an area of 224 dots in each direction. No bats, no slanting walls,
;  no area with an open side.
--------------------------------------------------------------------------*/

#ifndef __sdk_engine2d_bouncing_included
#define __sdk_engine2d_bouncing_included

#include "engine.h"

// What is left out is 0
typedef struct {
    USHORT8 left, top, right, bottom;       // first and last dot of the area in the field, the objects stay inside
    USHORT8 loss;                           // the edge takes 1/2^loss of the speed towards it, 0 = nothing
    USHORT8 steps;                          // at most so many per frame: 1, 2, 4, 8, 0 = 1. See below
    // aObject has bounced off aOther, or off the edge: aOther = NULL. The speeds are the new ones. The function may
    // change the objects, and remove them with type = NULL. NULL = nothing
    void    (*hit)(Object *aObject, Object *aOther);
} Bouncing;

// Once per frame. A fast object that could reach another in this frame goes in steps, else it would jump over it: the more
// steps, the fewer grazing hits are lost, and the longer the frame. Balls of 5 dots lose hardly any with steps of
// 2 dots, but some with steps of 4. The direction after a hit is true to about 1 degree, grazing to 3. At the edge an object stands until the next frame, so each contact is seen. It loses
// up to one frame of its way. State in the SDK, not reentrant.
void sdkMoveBouncing(UCHAR aGroup, const Bouncing *aBouncing);

#endif
