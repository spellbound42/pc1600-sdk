/*-------------------------------------------------------------------------
;  engine2d layer, building block: how the speed of an object changes
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"
#include "engine2d/motion.h"


#ifdef L_sdkAccelerateObject
void sdkAccelerateObject(Object *aObject, UCHAR aHeading, SHORT8 aAmount) {
    aObject->dx += sdkHeadingX[aHeading] * aAmount / 8;
    aObject->dy += sdkHeadingY[aHeading] * aAmount / 8;
}
#endif


#ifdef L_sdkApplyFriction
static SHORT16 slowDown(SHORT16 aSpeed, USHORT8 aFriction) {
    USHORT16 size = aSpeed < 0 ? -aSpeed : aSpeed;
    USHORT16 part = (size >> aFriction) + 1;

    size = part < size ? size - part : 0;
    return aSpeed < 0 ? -size : size;
}

void sdkApplyFriction(Object *aObject, USHORT8 aFriction, USHORT8 aRest) {
    SHORT16 dx = aObject->dx, dy = aObject->dy;
    SHORT16 rest = aRest;

    if (dx < rest && dx > -rest && dy < rest && dy > -rest) {
        dx = dy = 0;
    } else {
        dx = slowDown(dx, aFriction);
        dy = slowDown(dy, aFriction);
    }
    aObject->dx = dx;
    aObject->dy = dy;
}
#endif


#ifdef L_sdkIsGroupAtRest
BOOL sdkIsGroupAtRest(UCHAR aGroup) {
    const Object *each = gameGroups[aGroup].list;
    USHORT8 n;

    for (n = gameGroups[aGroup].count; n; n--, each++) {
        if (each->type && (each->dx | each->dy)) {
            return FALSE;
        }
    }
    return TRUE;
}
#endif
