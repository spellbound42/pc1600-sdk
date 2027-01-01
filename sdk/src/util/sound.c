/*-------------------------------------------------------------------------
;  util layer: sound effects on the buzzer
;  (c) spellbound
;
;  Port &18: b7 is the buzzer line, 1 at rest, b6 (BEEP OFF) stays as it is.
--------------------------------------------------------------------------*/

#include <stddef.h>
#include "PC1600.h"

// An effect that plays
typedef struct {
    const SoundPart *part;          // NULL: nothing plays
    USHORT8          framesLeft;
    USHORT8          count;
    USHORT16         delay;
} SoundPlayer;

extern SoundPlayer      _sdkEventSound;
extern UCHAR            _sdkEventRank;           // counts only while an event plays
extern SoundPlayer      _sdkBackgroundSound;
extern const SoundPart *_sdkBackgroundEffect;

void _sdkPlayTone(USHORT16 aDelay, SHORT16 aSlide, UCHAR aCount);
void _sdkPlayNoise(USHORT16 aDelay, SHORT16 aSlide, UCHAR aCount);
void _sdkStartSound(SoundPlayer *aPlayer, const SoundPart *aEffect);
void _sdkPlayPiece(SoundPlayer *aPlayer, BOOL aHear);


#ifdef L__sdkEventSound
SoundPlayer _sdkEventSound;
UCHAR       _sdkEventRank;
#endif


#ifdef L__sdkBackgroundSound
SoundPlayer      _sdkBackgroundSound;
const SoundPart *_sdkBackgroundEffect;
#endif


#ifdef L__sdkPlayTone
// aCount half waves. Assembler: exact timing, the macros of the header count its cycles.
void _sdkPlayTone(USHORT16 aDelay, SHORT16 aSlide, UCHAR aCount) __naked {
    aDelay; aSlide; aCount;                 // HL, DE, one byte on the stack
    __asm
        pop     iy                          ; return address
        dec     sp
        pop     bc                          ; B = aCount
    tone1:
        in      a, (_PORT_OPC)
        xor     a, #0x80
        out     (_PORT_OPC), a
        ld      c, h
    tone2:
        nop
        nop
        dec     c
        jr      nz, tone2
        add     hl, de
        djnz    tone1
        in      a, (_PORT_OPC)
        or      a, #0x80
        out     (_PORT_OPC), a
        jp      (iy)
    __endasm;
}
#endif


#ifdef L__sdkPlayNoise
static UCHAR shifter;                       // random bits

// aCount steps, in each the line is 0 or 1 at random. Assembler: exact timing, the macros of the
// header count its cycles.
void _sdkPlayNoise(USHORT16 aDelay, SHORT16 aSlide, UCHAR aCount) __naked {
    aDelay; aSlide; aCount;                 // HL, DE, one byte on the stack
    __asm
        pop     iy                          ; return address
        dec     sp
        pop     bc                          ; B = aCount
        ld      a, r
        or      a, #1                       ; the shift register must not be 0
        ld      (_shifter), a
    noise1:
        ld      a, (_shifter)
        add     a, a
        jr      nc, noise2
        xor     a, #0x1D
    noise2:
        ld      (_shifter), a
        and     a, #0x80
        ld      c, a
        in      a, (_PORT_OPC)
        and     a, #0x7F
        or      a, c
        out     (_PORT_OPC), a
        ld      c, h
    noise3:
        nop
        nop
        dec     c
        jr      nz, noise3
        add     hl, de
        djnz    noise1
        in      a, (_PORT_OPC)
        or      a, #0x80
        out     (_PORT_OPC), a
        jp      (iy)
    __endasm;
}
#endif


#ifdef L__sdkStartSound
void _sdkStartSound(SoundPlayer *aPlayer, const SoundPart *aEffect) {
    if (aEffect == NULL || aEffect->type == SOUND_TYPE_END) {
        aPlayer->part = NULL;
        return;
    }
    aPlayer->part = aEffect;
    aPlayer->framesLeft = aEffect->frames;
    aPlayer->count = aEffect->count;
    aPlayer->delay = aEffect->delay;
}
#endif


#ifdef L__sdkPlayPiece
static void hearPiece(const SoundPlayer *aPlayer) {
    const SoundPart *part = aPlayer->part;

    if (part->type == SOUND_TYPE_TONE) {
        _sdkPlayTone(aPlayer->delay, part->slide, aPlayer->count);
    } else {
        _sdkPlayNoise(aPlayer->delay, part->slide, aPlayer->count);
    }
}


// The next piece of an effect that plays. aHear FALSE: it goes on without being heard.
void _sdkPlayPiece(SoundPlayer *aPlayer, BOOL aHear) {
    const SoundPart *part = aPlayer->part;

    if (aHear) {
        hearPiece(aPlayer);
    }
    aPlayer->delay += part->next;
    aPlayer->count -= part->fewer;
    if (--aPlayer->framesLeft == 0) {
        _sdkStartSound(aPlayer, part + 1);
    }
}
#endif


#ifdef L_sdkStartEventSound
void sdkStartEventSound(const SoundPart *aEffect, UCHAR aRank) {
    if (_sdkEventSound.part == NULL || aRank >= _sdkEventRank) {
        _sdkEventRank = aRank;
        _sdkStartSound(&_sdkEventSound, aEffect);
    }
}
#endif


#ifdef L_sdkSetBackgroundSound
void sdkSetBackgroundSound(const SoundPart *aEffect) {
    if (aEffect != _sdkBackgroundEffect) {
        _sdkBackgroundEffect = aEffect;
        _sdkStartSound(&_sdkBackgroundSound, aEffect);
    }
}
#endif


#ifdef L_sdkPlaySoundFrame
void sdkPlaySoundFrame(void) {
    BOOL hear = TRUE;

    if (_sdkEventSound.part != NULL) {
        _sdkPlayPiece(&_sdkEventSound, TRUE);
        hear = FALSE;
    }
    if (_sdkBackgroundSound.part != NULL) {
        _sdkPlayPiece(&_sdkBackgroundSound, hear);
        if (_sdkBackgroundSound.part == NULL) {
            _sdkStartSound(&_sdkBackgroundSound, _sdkBackgroundEffect);
        }
    }
}
#endif


#ifdef L_sdkStopSounds
void sdkStopSounds(void) {
    _sdkEventSound.part = NULL;
    _sdkBackgroundSound.part = NULL;
    _sdkBackgroundEffect = NULL;
}
#endif


#ifdef L_sdkPlaySound
void sdkPlaySound(const SoundPart *aEffect) {
    SoundPlayer player;

    _sdkStartSound(&player, aEffect);
    while (player.part != NULL) {
        _sdkPlayPiece(&player, TRUE);
    }
}
#endif
