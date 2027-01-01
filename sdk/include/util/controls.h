/*-------------------------------------------------------------------------
;  util layer: the controls of a game, keyboard and gamepad together
;  (c) spellbound
;
;  The program asks for controls (CTL_) and does not care where they come from.
;  A table of the program says which key works which control. The keyboard is
;  enough. A gamepad is a second source of the same controls: it needs only a
;  call of sdkDetectGamepad at the start of the program, see util/gamepad.
;
;    static const KeyToControl keys[] = {
;        { KEYMTX_4,     CTL_LEFT  },
;        { KEYMTX_SPACE, CTL_SOUTH },
;        { KEYMTX_6,     CTL_RIGHT },
;        { 0 }
;    };
;
;  Several keys may work one control, one key several controls. Each strobe
;  takes about 0.4 ms: put the keys of one strobe one after the other, it is
;  then read only once.
;
;  In each frame, sdkClearControls first, then poll as often as the time allows:
;
;    sdkStartControls(keys);
;    for (;;) {
;        sdkClearControls();
;        ...                                 // sdkPollControls, at least once
;        if (sdkControlsDown & JUMP) ...
;        if (sdkControlsHeld & CTL_LEFT) ...
;    }
;
;  A press between two polls is lost. The key buffer and the BREAK latch are not
;  touched: call sdkWaitKeyRelease before returning to BASIC or using KEYGET.
;
;  Menus and pages of text wait for a key instead. There sdkWaitInput lets the
;  gamepad take part: its buttons, named CTL_ as well, stand for keys. It knows
;  nothing of the table above.
--------------------------------------------------------------------------*/

#ifndef __sdk_util_controls_included
#define __sdk_util_controls_included

#include "../types.h"

// The controls, named as the buttons of a gamepad. The lower byte is PORT_GAMEPAD_JOYSTICK, so the directions
// are D-pad and left stick.
#define CTL_LEFT    0x0001
#define CTL_RIGHT   0x0002
#define CTL_UP      0x0004
#define CTL_DOWN    0x0008
#define CTL_TL      0x0010
#define CTL_TR      0x0020
#define CTL_SOUTH   0x0040
#define CTL_EAST    0x0080

// The upper byte is PORT_GAMEPAD_BUTTONS, from there only with sdkPollControlsFull. No gamepad
// button presses CTL_EXTRA, they are free for keys such as sound on/off.
#define CTL_EXTRA1  0x0100
#define CTL_EXTRA2  0x0200
#define CTL_WEST    0x0400
#define CTL_NORTH   0x0800
#define CTL_EXTRA3  0x1000
#define CTL_EXTRA4  0x2000
#define CTL_START   0x4000
#define CTL_EXTRA5  0x8000U         // U keeps expressions at 16 bits

// A key of the matrix and the controls it works. { 0 } ends the table.
typedef struct {
    UCHAR    strobe;                // KEYMTX_ gives strobe and bit
    BYTE     bit;
    USHORT16 controls;              // CTL_
} KeyToControl;

// Buttons of the gamepad and the key they stand for in sdkWaitInput.
// { 0 } ends the table.
typedef struct {
    USHORT16 buttons;               // CTL_, any of them
    UCHAR    key;                   // key code, KEY_ or a character
} GamepadToKey;

// The controls of the frame, CTL_, from keys and gamepad. The program may clear bits, e.g. to block some.
extern USHORT16 sdkControlsHeld;    // down at a poll since sdkClearControls
extern USHORT16 sdkControlsDown;    // went down since sdkClearControls

#define WAIT_NO_LIMIT   255         // aMaxTicks of sdkWaitInput

// Sets the key table, which must stay valid. What is down at the first poll does not count as
// gone down. Call it also after a menu or a pause.
void sdkStartControls(const KeyToControl *aKeys);

// A frame begins: clears sdkControlsHeld and sdkControlsDown.
void sdkClearControls(void);

// Reads the keys of the table and the gamepad and adds them to sdkControlsHeld and sdkControlsDown.
// Use one of the two between two calls of sdkStartControls.
void sdkPollControls(void);         // gamepad: only the buttons of the lower byte, faster
void sdkPollControlsFull(void);     // gamepad: West, North and Start as well

// For menus, the other way round: gamepad buttons stand for keys. Waits for a key or button that goes down.
// Result: the key code, of a button as in aButtons. KEY_NONE after the time.
//   aKeys        the keys of the keyboard that count, KEY_NONE ends the list. NULL = every key. Without KEY_BREAK
//                in the list BREAK does not count either.
//   aButtons     the buttons of the gamepad that count, and their key codes, which need not be in aKeys. The first
//                entry that fits wins. NULL = no button.
//   aIgnoreHeld  TRUE: what is down at the call does not count before it was up, and the BREAK latch is cleared.
//                For the first wait after a game. FALSE: it counts if it went down since the last wait, so
//                a loop of short waits loses nothing.
//   aMaxTicks    the longest time in ticks (sdkTicks), up to 254. 0 = one look. WAIT_NO_LIMIT = until something comes.
//                A time limit needs sdkStartTicks.
// All other keys and buttons are ignored. A key counts once all keys were up, a button once all buttons were
// up, and each press counts once: all functions that wait share this state, the keys also with util/input.
// Works without sdkStartControls and without a gamepad.
UCHAR sdkWaitInput(const UCHAR *aKeys, const GamepadToKey *aButtons, BOOL aIgnoreHeld, UCHAR aMaxTicks);

// To repeat what a held button does: waits while one of aButtons (CTL_) is down. TRUE after aTicks ticks,
// FALSE as soon as they are released. Gamepad only, no keys. Needs sdkStartTicks.
BOOL sdkWaitGamepadHeld(USHORT16 aButtons, UCHAR aTicks);

#endif
