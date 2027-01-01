/*-------------------------------------------------------------------------
;  util layer: the controls of a game, keyboard and gamepad together
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"

// Some functions keep parameters and values in static variables: with more than the registers hold, the code
// is much shorter and faster than on the stack.

#define NO_STROBE       0xFF
#define UPPER_BUTTONS   (GP_WEST | GP_NORTH | GP_START)     // the others are in the lower byte

extern BOOL _sdkGamepadFound;                // of util/gamepad
extern BOOL _sdkKeyReleased;                 // of util/input
BOOL _sdkIsKeyIn(UCHAR aKey, const UCHAR *aKeys);

// Key table and the controls of the last poll
extern const KeyToControl *_sdkControlKeys;
extern USHORT16            _sdkLastControls;

// TRUE: all gamepad buttons were up since the last one that counted, shared by the functions that wait.
// FALSE at the start, a button held from before does not count.
extern BOOL _sdkGamepadReleased;

USHORT16 _sdkReadGamepadButtons(void);
UCHAR _sdkGetButtonDown(const GamepadToKey *aButtons);
void _sdkCollectControls(USHORT16 aControls);


#ifdef L_sdkControlsHeld
USHORT16 sdkControlsHeld;
#endif


#ifdef L_sdkControlsDown
USHORT16 sdkControlsDown;
#endif


#ifdef L__sdkControlKeys
const KeyToControl *_sdkControlKeys;
USHORT16            _sdkLastControls;
#endif


#ifdef L__sdkReadGamepadButtons
// All gamepad buttons as CTL_, 0 without the module.
USHORT16 _sdkReadGamepadButtons(void) {
    if (!_sdkGamepadFound) {
        return 0;
    }
    return PORT_GAMEPAD_JOYSTICK | (USHORT16)(PORT_GAMEPAD_BUTTONS & UPPER_BUTTONS) << 8;
}
#endif


#ifdef L__sdkCollectControls
// Adds the keys of the table to aControls, those of the gamepad, then both to the controls of the frame.
void _sdkCollectControls(USHORT16 aControls) {
    static USHORT16 all;
    static UCHAR    strobe;
    static BYTE     bits;
    const KeyToControl *key = _sdkControlKeys;
    BYTE    bit;

    all = aControls;
    strobe = NO_STROBE;
    while ((bit = key->bit)) {
        if (key->strobe != strobe) {
            strobe = key->strobe;
            bits = KEYSTRB(strobe);
        }
        if (!(bits & bit)) {
            all |= key->controls;
        }
        key++;
    }
    aControls = all;
    sdkControlsHeld |= aControls;
    sdkControlsDown |= aControls & ~_sdkLastControls;
    _sdkLastControls = aControls;
}
#endif


#ifdef L_sdkStartControls
void sdkStartControls(const KeyToControl *aKeys) {
    _sdkControlKeys = aKeys;
    _sdkLastControls = 0xFFFFU;
}
#endif


#ifdef L_sdkClearControls
void sdkClearControls(void) {
    sdkControlsHeld = 0;
    sdkControlsDown = 0;
}
#endif


#ifdef L_sdkPollControls
void sdkPollControls(void) {
    _sdkCollectControls(_sdkGamepadFound ? PORT_GAMEPAD_JOYSTICK : 0);
}
#endif


#ifdef L_sdkPollControlsFull
void sdkPollControlsFull(void) {
    _sdkCollectControls(_sdkReadGamepadButtons());
}
#endif


#ifdef L__sdkGamepadReleased
BOOL _sdkGamepadReleased;
#endif


#ifdef L__sdkGetButtonDown
// One look: the key code of a button that went down, as in aButtons, KEY_NONE if there is none.
UCHAR _sdkGetButtonDown(const GamepadToKey *aButtons) {
    static const GamepadToKey *button;
    USHORT16 pressed;

    button = aButtons;
    pressed = _sdkReadGamepadButtons();
    if (!pressed) {
        _sdkGamepadReleased = TRUE;
    }
    if (_sdkGamepadReleased && button) {
        for (; button->buttons; button++) {
            if (pressed & button->buttons) {
                _sdkGamepadReleased = FALSE;
                return button->key;
            }
        }
    }
    return KEY_NONE;
}
#endif


#ifdef L_sdkWaitInput
UCHAR sdkWaitInput(const UCHAR *aKeys, const GamepadToKey *aButtons, BOOL aIgnoreHeld, UCHAR aMaxTicks) {
    static const UCHAR *keys;
    static const GamepadToKey *buttons;
    static UCHAR start;
    UCHAR   key;

    keys = aKeys;
    buttons = aButtons;
    start = sdkTicks;
    if (aIgnoreHeld) {
        _sdkKeyReleased = FALSE;
        _sdkGamepadReleased = FALSE;
        if (BREAKCHK()) {
            BREAKRESET();
        }
    }
    do {
        key = sdkGetKeyDown();
        if (key == KEY_NONE || !_sdkIsKeyIn(key, keys)) {
            key = _sdkGetButtonDown(buttons);
        }
    } while (key == KEY_NONE && (aMaxTicks == WAIT_NO_LIMIT || (UCHAR)(sdkTicks - start) < aMaxTicks));
    return key;
}
#endif


#ifdef L_sdkWaitGamepadHeld
BOOL sdkWaitGamepadHeld(USHORT16 aButtons, UCHAR aTicks) {
    UCHAR   start = sdkTicks;

    _sdkGamepadReleased = FALSE;                // the held button counts, the next function does not take it as new
    while (_sdkReadGamepadButtons() & aButtons) {
        if ((UCHAR)(sdkTicks - start) >= aTicks) {
            return TRUE;
        }
    }
    return FALSE;
}
#endif
