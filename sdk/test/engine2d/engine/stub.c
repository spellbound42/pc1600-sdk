/*-------------------------------------------------------------------------
;  SDK test suite: stub of engine2d/engine
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../game.h"

// Written by the test, its functions are those below
const Contact gameContacts[4] = {{NO_GROUP}};

// buf: dots of the types
BYTE screen[LCD_LINES + 2][LCD_LINE_SIZE];  // with a line before and behind it

// What the engine calls, in its order
typedef struct {
    UCHAR   what;
    UCHAR   object1, object2;               // index in objects, 0 = none
} Call;
#define CALLS   120                         // the data must end below &F000, where the system RAM begins
Call calls[CALLS];
UCHAR called;

static void note(UCHAR aWhat, Object *aObject1, Object *aObject2) {
    if (called < CALLS) {
        calls[called].what = aWhat;
        calls[called].object1 = aObject1 ? aObject1 - objects : 0;
        calls[called++].object2 = aObject2 ? aObject2 - objects : 0;
    }
}

// --- What events mean ---

void act(Object *aObject)           { note('a', aObject, NULL); }
void actRemove(Object *aObject)     { note('a', aObject, NULL); aObject->type = NULL; }
void end(Object *aObject)           { note('e', aObject, NULL); }
void endRemove(Object *aObject)     { note('e', aObject, NULL); aObject->type = NULL; }
void endChange(Object *aObject)     { note('e', aObject, NULL); sdkChangeObjectType(aObject, aObject->type->info); }
void edge(Object *aObject)          { note('o', aObject, NULL); }

void touch(Object *aObject1, Object *aObject2)          { note('t', aObject1, aObject2); }
void touchRemove1(Object *aObject1, Object *aObject2)   { note('t', aObject1, aObject2); aObject1->type = NULL; }
void touchRemove2(Object *aObject1, Object *aObject2)   { note('t', aObject1, aObject2); aObject2->type = NULL; }
void touchSafe(Object *aObject1, Object *aObject2)      { note('t', aObject1, aObject2); aObject1->type = aObject1->type->info; }

// --- The game ---

static const KeyToControl keys[] = {{KEYMTX_4, CTL_LEFT}, {0}};
UCHAR framesLeft;
UCHAR held;                                 // a bit per frame: the button was held

void gameDraw(void) {
    note('d', NULL, NULL);
}

BOOL gameUpdate(void) {
    note('u', NULL, NULL);
    held = held << 1 | (sdkControlsHeld & CTL_LEFT);
    return framesLeft-- != 0;
}

// args[0]: ticks, args[1]: so many frames, and one more until gameUpdate ends it
void call_sdkRunEngine2D(void) {
    called = held = 0;
    framesLeft = ARG_BYTE(1);
    sdkRunEngine2D(ARG_BYTE(0));
}
void call_start(void) {
    sdkStartTicks();
    sdkStartControls(keys);
}

// args: index of the object, index of the type
void call_sdkChangeObjectType(void) { sdkChangeObjectType(&objects[ARG_BYTE(0)], &types[ARG_BYTE(1)]); }
// args: index of the object, heading, speed
void call_sdkSetObjectSpeed(void)   { sdkSetObjectSpeed(&objects[ARG_BYTE(0)], ARG_BYTE(1), ARG_BYTE(2)); }
void call_sdkIsGroupEmpty(void)     { RET_BYTE(sdkIsGroupEmpty(ARG_BYTE(0))); }
void call_sdkDrawObjects(void)      { sdkDrawObjects(screen[1]); }

void main(void) {
    agentRun();
}
