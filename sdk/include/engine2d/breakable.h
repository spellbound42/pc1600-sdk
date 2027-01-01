/*-------------------------------------------------------------------------
;  engine2d layer, building block: objects that break when something touches them
;  (c) spellbound
;
;  A broken object counts points, sounds and falls into pieces, as its type says:
;
;    static const Breakable rockBreak = {.points = 50, .becomes = &pieceType, .pieces = 2, .group = ROCKS, .scatter = 2};
;    static const ObjectType rockType = {..., .info = &rockBreak};
;    const Contact gameContacts[] = {{SHOTS, ROCKS, sdkBreakBoth}, ...
;
;  A type without info is just gone. sdkBreakObject is for contacts of the game that
;  break only one of the two, or not always.
--------------------------------------------------------------------------*/

#ifndef __sdk_engine2d_breakable_included
#define __sdk_engine2d_breakable_included

#include "engine.h"
#include "../util/sound.h"

// info of a type whose objects take part. What is left out is 0.
typedef struct {
    USHORT16 points;
    const SoundPart *sound;                 // event sound, NULL = none
    UCHAR   rank;                           // of the sound
    const ObjectType *becomes;              // so many pieces of this type appear in its place
    USHORT8 pieces;
    UCHAR   group;                          // of the pieces. The broken object has already left its own
    USHORT8 scatter;                        // speed of the pieces in random directions, as sdkSetObjectSpeed.
                                            // 0 = as their type says
} Breakable;

extern USHORT16 sdkScore;                   // set it to 0 when a game starts

void sdkBreakBoth(Object *aObject1, Object *aObject2);     // touch of a contact, aObject2 breaks first
void sdkBreakObject(Object *aObject);

#endif
