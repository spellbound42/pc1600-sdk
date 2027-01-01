/*-------------------------------------------------------------------------
;  engine2d layer: engine for realtime games with freely moving objects
;  (c) spellbound
--------------------------------------------------------------------------*/

#include <string.h>
#include "PC1600.h"
#include "engine2d/engine.h"


#ifdef L_sdkHeadingX
const SHORT8 sdkHeadingX[16] = {127, 117, 90, 49, 0, -49, -90, -117, -127, -117, -90, -49, 0, 49, 90, 117};
#endif


#ifdef L_sdkHeadingY
const SHORT8 sdkHeadingY[16] = {0, 49, 90, 117, 127, 117, 90, 49, 0, -49, -90, -117, -127, -117, -90, -49};
#endif


#ifdef L_sdkFieldWidth
// One object: sdkResetEngine2D sets all four.
USHORT8 sdkFieldWidth, sdkFieldHeight, sdkCameraX, sdkCameraY;
#endif


#ifdef L_sdkResetEngine2D
void sdkResetEngine2D(void) {
    const Group *group;

    sdkFieldWidth = LCD_LINE_SIZE;
    sdkFieldHeight = 8 * LCD_LINES;
    sdkCameraX = sdkCameraY = 0;
    for (group = gameGroups; group->count; group++) {
        memset(group->list, 0, group->count * sizeof(Object));
    }
}
#endif


#ifdef L_sdkAddObject
Object *sdkAddObject(UCHAR aGroup, const ObjectType *aType, SHORT16 aX, SHORT16 aY) {
    Object  *each = gameGroups[aGroup].list;
    USHORT8 n;

    for (n = gameGroups[aGroup].count; n; n--, each++) {
        if (!each->type) {
            each->type = aType;
            memcpy(&each->dx, &aType->dx, 5);           // dx, dy, life
            each->x = aX;
            each->y = aY;
            each->image = 0;
            each->untilAct = aType->every;
            each->data = 0;
            return each;
        }
    }
    return NULL;
}
#endif


#ifdef L_sdkChangeObjectType
void sdkChangeObjectType(Object *aObject, const ObjectType *aType) {
    aObject->type = aType;
    aObject->life = aType->life;
    aObject->untilAct = aType->every;
}
#endif


#ifdef L_sdkIsGroupEmpty
BOOL sdkIsGroupEmpty(UCHAR aGroup) {
    const Object *each = gameGroups[aGroup].list;
    USHORT8 n;

    for (n = gameGroups[aGroup].count; n; n--, each++) {
        if (each->type) {
            return FALSE;
        }
    }
    return TRUE;
}
#endif


#ifdef L_sdkSetObjectSpeed
void sdkSetObjectSpeed(Object *aObject, UCHAR aHeading, USHORT8 aSpeed) {
    aObject->dx = sdkHeadingX[aHeading] * aSpeed;
    aObject->dy = sdkHeadingY[aHeading] * aSpeed;
}
#endif


#ifdef L_sdkDrawObjects
static void drawObject(BYTE *aScreen, const Object *aObject) {
    const ObjectType *type;
    const BYTE *dots;
    UCHAR   image = aObject->image;
    SHORT16 x;
    SHORT8  y;

    if (image == NO_IMAGE) {
        return;
    }
    x = (UCHAR)(DOT_X(aObject) - sdkCameraX);
    if ((UCHAR)x >= LCD_LINE_SIZE) {
        x -= 256;
    }
    y = DOT_Y(aObject) - sdkCameraY;
    type = aObject->type;
    dots = type->dots;
    if (image) {
        dots += (USHORT16)(type->width * type->strips) * image;
    }
    if (type->strips == 1) {                // most objects, the way over the large sprite takes longer
        sdkDrawSprite(aScreen, dots, type->width, x, y);
    } else {
        sdkDrawLargeSprite(aScreen, dots, type->width, x, y, type->strips);
    }
}

void sdkDrawObjects(BYTE *aScreen) {
    const Group *group;
    const Object *each;
    USHORT8 n;

    for (group = gameGroups; group->count; group++) {
        each = group->list;
        for (n = group->count; n; n--, each++) {
            if (each->type) {
                drawObject(aScreen, each);
            }
        }
    }
}
#endif


#ifdef L_sdkRunEngine2D
static void moveObject(Object *aObject) {
    const ObjectType *type = aObject->type;

    if (aObject->life && !--aObject->life) {
        if (type->end) {
            type->end(aObject);
        } else {
            aObject->type = NULL;
        }
        if (!(type = aObject->type)) {
            return;
        }
    }
    if (!(type->flags & OBJECT_SELF_MOVING)) {
        aObject->x += aObject->dx;
        aObject->y += aObject->dy;
    }
    if ((DOT_X(aObject) >= sdkFieldWidth && DOT_X(aObject) <= (UCHAR)-type->width)
            || (DOT_Y(aObject) >= sdkFieldHeight && DOT_Y(aObject) <= (UCHAR)-type->height)) {
        if (type->edge) {
            type->edge(aObject);
        } else {
            aObject->type = NULL;
        }
    }
}

static BOOL isTouching(const Object *aObject1, const Object *aObject2) {
    const ObjectType *type1 = aObject1->type;
    const ObjectType *type2 = aObject2->type;
    UCHAR   distance, size;                 // short steps: SDCC 4.2.0 makes wrong code of one long expression

    if (type2->flags & OBJECT_SAFE) {
        return FALSE;
    }
    distance = DOT_X(aObject1) + type1->width - 1 - DOT_X(aObject2);
    size = type1->width + type2->width - 1;
    if (distance >= size) {
        return FALSE;
    }
    distance = DOT_Y(aObject1) + type1->height - 1 - DOT_Y(aObject2);
    size = type1->height + type2->height - 1;
    return distance < size;
}

// All objects of the group that aObject touches
static void checkObject(Object *aObject, const Contact *aContact) {
    const Group *group = &gameGroups[aContact->group2];
    Object  *each = group->list;
    USHORT8 n;

    for (n = group->count; n; n--, each++) {
        if (each->type && isTouching(aObject, each)) {
            aContact->touch(aObject, each);
            if (!aObject->type || (aObject->type->flags & OBJECT_SAFE)) {
                return;
            }
        }
    }
}

static void checkContacts(void) {
    const Contact *contact;
    const Group *group;
    Object  *each;
    USHORT8 n;

    for (contact = gameContacts; contact->group1 != NO_GROUP; contact++) {
        group = &gameGroups[contact->group1];
        each = group->list;
        for (n = group->count; n; n--, each++) {
            if (each->type && !(each->type->flags & OBJECT_SAFE)) {
                checkObject(each, contact);
            }
        }
    }
}

static void moveAll(void) {
    const Group *group;
    Object  *each;
    USHORT8 n;

    for (group = gameGroups; group->count; group++) {
        each = group->list;
        for (n = group->count; n; n--, each++) {
            if (each->type) {
                moveObject(each);
            }
        }
    }
}

static void actAll(void) {
    const Group *group;
    Object  *each;
    USHORT8 n;

    for (group = gameGroups; group->count; group++) {
        each = group->list;
        for (n = group->count; n; n--, each++) {
            if (each->type && each->type->act && !--each->untilAct) {
                each->untilAct = each->type->every;
                each->type->act(each);
            }
        }
    }
}

void sdkRunEngine2D(UCHAR aTicks) {
    sdkStartFrame();
    for (;;) {
        sdkClearControls();
        gameDraw();
        sdkFinishFrame(aTicks);
        if (BREAKCHK()) {
            return;
        }
        actAll();
        if (!gameUpdate()) {
            return;
        }
        moveAll();
        checkContacts();
    }
}
#endif
