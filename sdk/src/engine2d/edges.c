/*-------------------------------------------------------------------------
;  engine2d layer, building block: what happens at the edge of the field
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"
#include "engine2d/edges.h"


#ifdef L_sdkWrapObject
void sdkWrapObject(Object *aObject) {
    const ObjectType *type = aObject->type;

    if (DOT_X(aObject) >= sdkFieldWidth && DOT_X(aObject) <= (UCHAR)-type->width) {
        DOT_X(aObject) = aObject->dx < 0 ? sdkFieldWidth - 1 : (UCHAR)(1 - type->width);
    }
    if (DOT_Y(aObject) >= sdkFieldHeight && DOT_Y(aObject) <= (UCHAR)-type->height) {
        DOT_Y(aObject) = aObject->dy < 0 ? sdkFieldHeight - 1 : (UCHAR)(1 - type->height);
    }
}
#endif
