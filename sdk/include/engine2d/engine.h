/*-------------------------------------------------------------------------
;  engine2d layer: engine for realtime games with freely moving objects
;  (c) spellbound
;
;  The game describes its objects by tables. The engine moves and draws them, notices
;  what touches what, and keeps the pace. It does not know what a contact means: it
;  calls the function that the table names for it. That is one of the game, or a
;  ready-made building block. The blocks have headers of their own: breakable.h,
;  edges.h, spawning.h, motion.h, bouncing.h.
;
;  Not part of PC1600.h, a game includes it itself:
;    #include "PC1600.h"
;    #include "engine2d/engine.h"
;
;  The game supplies:
;    tables      gameGroups, gameContacts, and the types of objects
;    memory      the objects of the groups, the screen buffer
;    functions   gameDraw, gameUpdate, touch of the contacts; act, end, edge of a type where needed
;
;  Before sdkRunEngine2D: sdkStartTicks, sdkStartControls, sdkResetEngine2D. After a pause
;  or a page of text within gameUpdate: sdkStartControls and sdkStartFrame.
;  State in the SDK, not reentrant.
--------------------------------------------------------------------------*/

#ifndef __sdk_engine2d_engine_included
#define __sdk_engine2d_engine_included

#include "../types.h"

// Positions and speeds are in 1/256 dots. The dot of a position wraps: 253 is 3 dots left of or above the field.
#define DOTS(n)     ((SHORT16)((n) * 256L))  // for constants, L: up to 255 dots
#define DOT_X(o)    (((UCHAR *)&(o)->x)[1])
#define DOT_Y(o)    (((UCHAR *)&(o)->y)[1])

typedef struct ObjectType ObjectType;
typedef struct Object Object;

// --- Tables of the game ---

// A type of object. Name the fields, what is left out is 0:
//   static const ObjectType rockType = {.dots = rockDots, .width = 5, .height = 5, .strips = 1, .dx = DOTS(2)};
struct ObjectType {
    // look
    const BYTE *dots;                       // pictures one after the other
    USHORT8 width, height;                  // dots, at least 1
    USHORT8 strips;                         // of 8 dots, as sdkDrawLargeSprite
    // way and life
    SHORT16 dx, dy;                         // per frame, added by the engine unless OBJECT_SELF_MOVING
    USHORT8 life;                           // frames, 0 = no end
    BYTE    flags;                          // OBJECT_
    USHORT8 every;                          // frames from one act to the next, at least 1
    // What events mean: functions of the game or of a building block. They may change the object, and
    // remove it with type = NULL.
    void    (*act)(Object *aObject);        // every so many frames, NULL = nothing
    void    (*end)(Object *aObject);        // its life is over, NULL = it is gone
    void    (*edge)(Object *aObject);       // it has left the field completely, NULL = it is gone
    // for the functions of the contacts, the engine does not look at it
    const void *info;
};
#define OBJECT_SAFE     0x01                // touches nothing
#define OBJECT_SELF_MOVING  0x02            // the engine does not add dx, dy: act or gameUpdate moves it. All else as usual

struct Object {
    const ObjectType *type;                 // NULL = free
    SHORT16 dx, dy;                         // dx, dy, life in the order of the type
    USHORT8 life;
    SHORT16 x, y;                           // top left, place in the field
    UCHAR   image;                          // number of the picture, 0 at first. NO_IMAGE = draw nothing
    USHORT8 untilAct;
    BYTE    data;                           // for the game, 0 at first
};

#define NO_IMAGE        0xFF

typedef struct {
    Object  *list;
    USHORT8 count;
} Group;

typedef struct {
    UCHAR   group1, group2;                 // index in gameGroups, two different ones
    // Two objects touch, one of each group. The function may change them, and remove them with type = NULL.
    // An object of group1 is told all of group2 that it touches, until it is removed or safe.
    void    (*touch)(Object *aObject1, Object *aObject2);
} Contact;

extern const Group gameGroups[];            // moved and drawn in this order, count 0 ends it
extern const Contact gameContacts[];        // group1 = NO_GROUP ends it
#define NO_GROUP    0xFF

// --- Functions of the game, called once per frame ---

void gameDraw(void);                        // the whole picture: background, sdkDrawObjects, output to the LCD
BOOL gameUpdate(void);                      // after the acts, before the objects move. FALSE = end

// --- Engine ---

// The field the objects live in, and the part of it that the screen shows. sdkResetEngine2D sets both to the
// screen. The field and twice the largest object: at most 256 dots in each direction, else objects at opposite
// edges touch.
extern USHORT8 sdkFieldWidth, sdkFieldHeight;       // dots
extern USHORT8 sdkCameraX, sdkCameraY;              // top left dot of the screen in the field

// No objects, field and camera as the screen.
void sdkResetEngine2D(void);

// Frames of aTicks ticks until BREAK or gameUpdate ends it. A frame: gameDraw, sdkFinishFrame, the acts, gameUpdate,
// the objects move, the contacts.
void sdkRunEngine2D(UCHAR aTicks);

// Draws all groups into aScreen, the objects add their dots.
void sdkDrawObjects(BYTE *aScreen);

// A new object in the group, NULL = no room.
Object *sdkAddObject(UCHAR aGroup, const ObjectType *aType, SHORT16 aX, SHORT16 aY);

// It keeps place, speed, image and data. Its life and the time to its next act begin anew.
void sdkChangeObjectType(Object *aObject, const ObjectType *aType);

BOOL sdkIsGroupEmpty(UCHAR aGroup);

// The 16 headings: 0 = right, 4 = down, 8 = left, 12 = up. Length 127, so a speed of 2 is about 1 dot per frame.
extern const SHORT8 sdkHeadingX[16], sdkHeadingY[16];
void sdkSetObjectSpeed(Object *aObject, UCHAR aHeading, USHORT8 aSpeed);

#endif
