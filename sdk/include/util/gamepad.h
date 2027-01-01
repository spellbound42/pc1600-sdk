/*-------------------------------------------------------------------------
;  util layer: a gamepad on the bus extension module MEP r4, software v7.1
;  and up
;  (c) spellbound
;
;  The module gives the state of the gamepad through ports. Buttons are named
;  as in the Linux input layer: by position, not by label. Programs that need
;  no analog values use util/controls, which joins the gamepad and the keyboard.
;
;  Call sdkDetectGamepad once at the start of the program. Until it has found
;  the ports, no function reads them, so a program runs without the module.
;  Without the module, and without a gamepad on it, all buttons and triggers
;  read 0 and the sticks stand in the middle.
--------------------------------------------------------------------------*/

#ifndef __sdk_util_gamepad_included
#define __sdk_util_gamepad_included

#include "../types.h"

// Ports of the module. Read them only after sdkDetectGamepad found them.
__sfr __at (0x92) PORT_GAMEPAD_JOYSTICK;    // GP_LEFT .. GP_JOY_EAST
__sfr __at (0x93) PORT_GAMEPAD_LEFT;        // left stick, X in b0-b3, Y in b4-b7
__sfr __at (0x94) PORT_GAMEPAD_RIGHT;       // right stick, X in b0-b3, Y in b4-b7
__sfr __at (0x95) PORT_GAMEPAD_TRIGGERS;    // TL2 in b0-b3, TR2 in b4-b7
__sfr __at (0x96) PORT_GAMEPAD_BUTTONS;     // GP_SOUTH .. GP_START
__sfr __at (0x97) PORT_GAMEPAD_DPAD;        // GP_LEFT .. GP_DOWN
__sfr __at (0x9E) PORT_GAMEPAD_CHECK;       // gives the complement of the value written last
__sfr __at (0x9F) PORT_GAMEPAD_VERSION;     // software of the module, major in b4-b7, minor in b0-b3

// GamepadState.joystick: D-pad and left stick together, a direction from half of the stick's way
// on. The directions are also those of GamepadState.dpad.
#define GP_LEFT         0x01
#define GP_RIGHT        0x02
#define GP_UP           0x04
#define GP_DOWN         0x08
#define GP_JOY_TL       0x10
#define GP_JOY_TR       0x20
#define GP_JOY_SOUTH    0x40
#define GP_JOY_EAST     0x80

// GamepadState.buttons
#define GP_SOUTH        0x01        // DS4 cross,    Xbox A
#define GP_EAST         0x02        // DS4 circle,   Xbox B
#define GP_WEST         0x04        // DS4 square,   Xbox X
#define GP_NORTH        0x08        // DS4 triangle, Xbox Y
#define GP_TL           0x10        // DS4 L1,       Xbox LB
#define GP_TR           0x20        // DS4 R1,       Xbox RB
#define GP_START        0x40        // DS4 options,  Xbox menu

#define GP_AXIS_MIN     1           // stick axes, X grows to the right, Y downwards
#define GP_AXIS_MIDDLE  8
#define GP_AXIS_MAX     15
#define GP_TRIGGER_MAX  15          // analog triggers, 0 = released

typedef struct {
    BYTE    joystick;               // GP_LEFT .. GP_JOY_EAST
    USHORT8 leftX, leftY;           // left stick, GP_AXIS_
    USHORT8 rightX, rightY;         // right stick
    USHORT8 tl2, tr2;               // analog triggers, DS4 L2/R2, Xbox LT/RT
    BYTE    buttons;                // GP_SOUTH .. GP_START
    BYTE    dpad;                   // GP_LEFT .. GP_DOWN
} GamepadState;

// Looks for the gamepad ports. TRUE = the module is there and its software knows gamepads, also
// when no gamepad is connected. The SDK keeps the result for all functions that read the ports.
BOOL sdkDetectGamepad(void);

// Reads all ports into aState.
void sdkReadGamepad(GamepadState *aState);

#endif
