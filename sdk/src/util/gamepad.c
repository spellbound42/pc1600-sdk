/*-------------------------------------------------------------------------
;  util layer: a gamepad on the bus extension module MEP r4
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "PC1600.h"

#define MIN_VERSION     0x71        // software 7.1, the first one with PORT_GAMEPAD_CHECK
#define STICK_MIDDLE    (BYTE)(GP_AXIS_MIDDLE << 4 | GP_AXIS_MIDDLE)     // both axes

// TRUE: sdkDetectGamepad found the ports. Also read by util/controls.
extern BOOL _sdkGamepadFound;


#ifdef L__sdkGamepadFound
BOOL _sdkGamepadFound;
#endif


#ifdef L_sdkDetectGamepad
// Older software gives the value itself, an open port gives anything: neither gives the
// complement of two values chosen here.
BOOL sdkDetectGamepad(void) {
    _sdkGamepadFound = FALSE;
    PORT_GAMEPAD_CHECK = 0x5A;
    if (PORT_GAMEPAD_CHECK == 0xA5) {
        PORT_GAMEPAD_CHECK = 0xA5;
        if (PORT_GAMEPAD_CHECK == 0x5A && PORT_GAMEPAD_VERSION >= MIN_VERSION) {
            _sdkGamepadFound = TRUE;
        }
    }
    return _sdkGamepadFound;
}
#endif


#ifdef L_sdkReadGamepad
void sdkReadGamepad(GamepadState *aState) {
    BYTE left     = STICK_MIDDLE;
    BYTE right    = STICK_MIDDLE;
    BYTE triggers = 0;

    aState->joystick = 0;
    aState->buttons = 0;
    aState->dpad = 0;
    if (_sdkGamepadFound) {
        aState->joystick = PORT_GAMEPAD_JOYSTICK;
        aState->buttons = PORT_GAMEPAD_BUTTONS;
        aState->dpad = PORT_GAMEPAD_DPAD;
        left = PORT_GAMEPAD_LEFT;
        right = PORT_GAMEPAD_RIGHT;
        triggers = PORT_GAMEPAD_TRIGGERS;
    }
    aState->leftX = left & 0x0F;
    aState->leftY = left >> 4;
    aState->rightX = right & 0x0F;
    aState->rightY = right >> 4;
    aState->tl2 = triggers & 0x0F;
    aState->tr2 = triggers >> 4;
}
#endif
