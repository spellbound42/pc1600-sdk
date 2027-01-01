/*-------------------------------------------------------------------------
;  SDK test suite: stub of util/controls
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

// sdkControlsHeld, sdkControlsDown and _sdkGamepadFound are read and set by their address

static const KeyToControl keys[] = {
    { KEYMTX_S,     CTL_EXTRA1 },
    { KEYMTX_4,     CTL_LEFT   },
    { KEYMTX_7,     CTL_UP     },               // same strobe as 4
    { KEYMTX_ENTER, CTL_TL     },
    { KEYMTX_SPACE, CTL_TL     },               // two keys, one control
    { KEYMTX_6,     CTL_RIGHT  },
    { KEYMTX_BREAK, CTL_EAST   },
    { KEYMTX_1,     CTL_START | CTL_EXTRA5 },   // a strobe again, one key, two controls
    { 0 }
};

static const KeyToControl otherKeys[] = {
    { KEYMTX_4, CTL_NORTH },
    { 0 }
};

static const KeyToControl noKeys[] = { { 0 } };

static const KeyToControl *const tables[] = { keys, otherKeys, noKeys };

static const GamepadToKey menuButtons[] = {
    { CTL_SOUTH | CTL_TL, KEY_ENTER },
    { CTL_LEFT,           KEY_LEFT  },
    { CTL_START,          'S'       },
    { 0 }
};

static const GamepadToKey noButtons[] = { { 0 } };

static const GamepadToKey *const buttonTables[] = { NULL, menuButtons, noButtons };

// 'S', a target of menuButtons, is not in the list
static const UCHAR listedKeys[] = { KEY_ENTER, 'B', KEY_NONE };

// args[0]: index of the table
void call_sdkStartControls(void)      { sdkStartControls(tables[ARG_BYTE(0)]); }
void call_sdkClearControls(void)      { sdkClearControls(); }
void call_sdkPollControls(void)       { sdkPollControls(); }
void call_sdkPollControlsFull(void)   { sdkPollControlsFull(); }
// args[0]: 0 = NULL, 1 = listedKeys. args[1]: 0 = NULL, 1 = menuButtons, 2 = an empty table. args[2]: ignore
// what is held, args[3]: ticks
void call_sdkWaitInput(void) {
    RET_BYTE(sdkWaitInput(ARG_BYTE(0) ? listedKeys : NULL, buttonTables[ARG_BYTE(1)], ARG_BYTE(2), ARG_BYTE(3)));
}

// args[0], args[1]: buttons, args[2]: ticks
void call_sdkWaitGamepadHeld(void)    { RET_BYTE(sdkWaitGamepadHeld(ARG_WORD(0), ARG_BYTE(2))); }

// checks
void call_sdkStartTicks(void)         { sdkStartTicks(); }
void call_sdkGetKeyDown(void)         { RET_BYTE(sdkGetKeyDown()); }
void call_BREAKCHK(void)              { RET_BYTE(BREAKCHK()); }

void main(void) {
    agentRun();
}
