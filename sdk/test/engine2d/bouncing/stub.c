/*-------------------------------------------------------------------------
;  SDK test suite: stub of engine2d/bouncing
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../game.h"
#include "engine2d/bouncing.h"

Bouncing bouncing;                          // set by the test

// The calls of hit in the last frame: indices in objects, 0 = none
#define HITS    40
UCHAR hits[HITS][2];
UCHAR hitCount;

void hit(Object *aObject, Object *aOther) {
    if (hitCount < HITS) {
        hits[hitCount][0] = aObject - objects;
        hits[hitCount++][1] = aOther ? aOther - objects : 0;
    }
}
void hitRemove1(Object *aObject, Object *aOther)    { hit(aObject, aOther); aObject->type = NULL; }
void hitRemove2(Object *aObject, Object *aOther)    { hit(aObject, aOther); aOther->type = NULL; }
void hitSafe(Object *aObject, Object *aOther)       { hit(aObject, aOther); aObject->type = aObject->type->info; }

// args: group
void call_sdkMoveBouncing(void) {
    hitCount = 0;
    sdkMoveBouncing(ARG_BYTE(0), &bouncing);
}

void main(void) {
    agentRun();
}
