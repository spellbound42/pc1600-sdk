/*-------------------------------------------------------------------------
;  util layer: sound effects on the buzzer
;  (c) spellbound
;
;  For melodies use SOUT of the ROM layer. The CPU switches the buzzer itself,
;  so a sound takes the time it lasts. In a running program an effect is
;  therefore cut into short pieces, one per frame, silent in between.
;
;  An effect is a table of parts. A part answers three questions:
;    What does a piece sound like?          aMs long, from aFrom to aTo Hz
;    How often does it come?                in aFrames frames, one piece each
;    Where does the pitch move meanwhile?   aFrom moves to aEnd Hz over the part,
;                                           aTo along with it. aEnd = aFrom: no move
;
;    static const SoundPart shot[]  = { SOUND_TONE(14, 3500, 1000, 1, 3500), SOUND_END };
;    static const SoundPart crash[] = { SOUND_NOISE(25, 6000, 2500, 5, 6000),
;                                       SOUND_NOISE(30, 2500, 2000, 14, 1450), SOUND_END };
;
;  There is one buzzer, so one sound is heard at a time. Two roles share it:
;    event        plays once. One of the same or a higher rank replaces it, one
;                 of a lower rank is dropped
;    background   plays again and again. Not heard while an event plays, but
;                 it goes on
;
;  The length is about right, the pitch up to 7 % higher than given: the
;  interrupts take a part of the time.
;
;  BEEP OFF: call BONOFF. The effects are silent then and take the same time.
;  Interrupts stay enabled, so the ticks go on. State in the SDK, not reentrant.
--------------------------------------------------------------------------*/

#ifndef __sdk_util_sound_included
#define __sdk_util_sound_included

#include "../types.h"

// A part of an effect. Written by the macros below, the fields are internal.
typedef struct {
    UCHAR    type;
    USHORT8  frames;
    USHORT8  count;                 // half waves of a tone, steps of noise
    USHORT16 delay;                 // length of a half wave or a step, 1/256 loops
    SHORT16  slide;                 // added to the delay after each of them
    SHORT16  next;                  // added to the first delay after each frame
    SHORT8   fewer;                 // taken off the count after each frame: a deeper piece is no longer
} SoundPart;

#define SOUND_TYPE_END      0
#define SOUND_TYPE_TONE     1
#define SOUND_TYPE_NOISE    2

// Parts of an effect, constant expressions, see above. Limits of a piece: 255 half waves of a tone
// or steps of noise (30 ms: 4250 and 8500 Hz), lowest pitch 242 Hz for a tone, 480 Hz for noise.
// They hold for aFrom, aTo and aEnd, and for the pitch at the end of the last piece. Beyond them SDCC warns: "dividing by 0" (warning 122).
#define SOUND_TONE(aMs, aFrom, aTo, aFrames, aEnd) \
    SOUND_PART(SOUND_TYPE_TONE, aFrames, SOUND_TONE_COUNT(aMs, aFrom, aTo), \
               SOUND_TONE_DELAY(aFrom), SOUND_TONE_DELAY(aTo), SOUND_TONE_DELAY(aEnd), aFrom, aEnd)
#define SOUND_NOISE(aMs, aFrom, aTo, aFrames, aEnd) \
    SOUND_PART(SOUND_TYPE_NOISE, aFrames, SOUND_NOISE_COUNT(aMs, aFrom, aTo), \
               SOUND_NOISE_DELAY(aFrom), SOUND_NOISE_DELAY(aTo), SOUND_NOISE_DELAY(aEnd), aFrom, aEnd)
#define SOUND_END   { SOUND_TYPE_END }      // ends an effect

// Starts an event if its rank is the same or higher than that of the event that plays.
// NULL: no event, under the same condition.
void sdkStartEventSound(const SoundPart *aEffect, UCHAR aRank);

// The background from now on, NULL = none. The effect that plays there already goes on, so the
// program can call this in every frame.
void sdkSetBackgroundSound(const SoundPart *aEffect);

// Plays the next piece, once per frame, in the time that is left. Without a sound it returns at once.
void sdkPlaySoundFrame(void);

// Ends the event and the background.
void sdkStopSounds(void);

// Plays a whole effect without pauses, the program stands still. The event and the background
// stay as they are.
void sdkPlaySound(const SoundPart *aEffect);


// --- Arithmetic of the macros, not for programs ---

// CPU cycles per second without the wait cycles of the memory and the time of the interrupts, measured. Cycles of a loop and,
// beside the loops, of a half wave and of a step.
#define SOUND_CYCLES        3000000L
#define SOUND_LOOP          24L
#define SOUND_TONE_REST     62L
#define SOUND_NOISE_REST    117L

#define SOUND_TONE_DELAY(aHz)   ((SOUND_CYCLES / 2 / (aHz) - SOUND_TONE_REST) * 256 / SOUND_LOOP)
#define SOUND_NOISE_DELAY(aHz)  ((SOUND_CYCLES / (aHz) - SOUND_NOISE_REST) * 256 / SOUND_LOOP)

// Half waves or steps in aMs, the pitch moving from aFrom to aTo
#define SOUND_TONE_COUNT(aMs, aFrom, aTo)   (4L * (aFrom) * (aTo) / ((aFrom) + (aTo)) * (aMs) / 1000)
#define SOUND_NOISE_COUNT(aMs, aFrom, aTo)  (2L * (aFrom) * (aTo) / ((aFrom) + (aTo)) * (aMs) / 1000)

#define SOUND_IS_IN(aValue, aMin, aMax)     ((aValue) >= (aMin) && (aValue) <= (aMax))
#define SOUND_ROUND(aValue, aDivisor)       (((aValue) * 2 / (aDivisor) + ((aValue) >= 0 ? 1 : -1)) / 2)
#define SOUND_FEWER(aCount, aFrames, aFrom, aEnd) \
    SOUND_ROUND((aCount) * ((aFrom) - (aEnd)) / (aFrom), aFrames)

// A division by a condition is a division by 0 where a value is out of its limits.
#define SOUND_PART(aType, aFrames, aCount, aDelay, aDelayTo, aDelayEnd, aFrom, aEnd) { \
    aType, \
    (aFrames) / SOUND_IS_IN(aFrames, 1, 255), \
    (USHORT8)((aCount) / SOUND_IS_IN(aCount, 1, 255)), \
    (USHORT16)((aDelay) / SOUND_IS_IN(aDelay, 256, 65535)), \
    (SHORT16)(((aDelayTo) - (aDelay)) / (aCount) / SOUND_IS_IN(aDelayTo, 256, 65535)), \
    (SHORT16)(((aDelayEnd) - (aDelay)) / (aFrames) / (SOUND_IS_IN(aDelayEnd, 256, 65535) \
              && SOUND_IS_IN((aDelayEnd) + (aDelayTo) - (aDelay), 256, 65535))), \
    (SHORT8)(SOUND_FEWER(aCount, aFrames, aFrom, aEnd) \
             / SOUND_IS_IN((aCount) - SOUND_FEWER(aCount, aFrames, aFrom, aEnd) * ((aFrames) - 1), 1, 255)) }

#endif
