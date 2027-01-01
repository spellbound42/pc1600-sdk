/*-------------------------------------------------------------------------
;  engine2d layer, building block: objects that break when something touches them
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"
#include "engine2d/breakable.h"


#ifdef L_sdkScore
USHORT16 sdkScore;
#endif


#ifdef L_sdkBreakObject
void sdkBreakObject(Object *aObject) {
    const Breakable *info = aObject->type->info;
    Object  *piece;
    USHORT8 n;

    aObject->type = NULL;
    if (!info) {
        return;
    }
    sdkScore += info->points;
    if (info->sound) {
        sdkStartEventSound(info->sound, info->rank);
    }
    for (n = info->pieces; n; n--) {
        piece = sdkAddObject(info->group, info->becomes, aObject->x, aObject->y);
        if (piece && info->scatter) {
            sdkSetObjectSpeed(piece, sdkRandomByte() & 15, info->scatter);
        }
    }
}
#endif


#ifdef L_sdkBreakBoth
void sdkBreakBoth(Object *aObject1, Object *aObject2) {
    sdkBreakObject(aObject2);
    sdkBreakObject(aObject1);
}
#endif
