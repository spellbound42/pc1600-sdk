# Input: keys, gamepad, controls

The input functions of the SDK work on two levels:

1. **The physical devices.** These are the keyboard of the PC-1600 and a gamepad. The program asks for a certain key or
   reads the state of the gamepad. The gamepads need a hardware extension, the bus extension module MEP r4 with software
   7.1 or higher.
2. **A virtual controller.** It hides both devices: the program does not see if a key or the gamepad gave the input. It can
   be asked in two ways:
   - **Poll:** which controls are held, which were just pressed? The program asks again and again and goes on meanwhile.
     Several at once are possible. For games in which the world goes on by itself. The frames of the layer `game` and the
     engine `engine2d` work like this.
   - **Wait:** what does the player do next? The program stops until a key or a button comes, or until a time limit. The
     answer is a key, and a button of the gamepad can stand for a key. For puzzles, games with turns, and menus.

Level 2 is for all that is controlled by keys or a gamepad. Level 1 is for text, for programs without a gamepad, and for
what only one device has, such as the analog values of the sticks.

**The keyboard is always enough.** A gamepad is an extra that a program can offer. Without one the virtual controller works
with the keys alone.

This document shows which function is for what, then goes through the two levels, and ends with what to observe when
ways of input are mixed. The exact description of each function is in the headers. Which key and which button should do
what in a game is in [`game-controls.md`](game-controls.md).

## 1. What do I need?

| The program | Take | Header | Section |
|---|---|---|---|
| lets the user type text or numbers | `KEYGET` | [`rom/keyboard`](../include/rom/keyboard.h) | [Keys](#keys) |
| asks for a confirmation | `sdkAskYesNo`, `sdkWaitKeyPress` | [`util/input`](../include/util/input.h) | [Keys](#keys) |
| uses the analog values of sticks and triggers | `sdkReadGamepad` | [`util/gamepad`](../include/util/gamepad.h) | [Gamepad](#gamepad) |
| goes on by itself and polls the controls, held or just pressed | `sdkControlsHeld`, `sdkControlsDown` | [`util/controls`](../include/util/controls.h) | [Poll](#poll-controls) |
| waits for the next step, in a puzzle, a menu or on a page of text | `sdkWaitInput`, without a gamepad `sdkWaitKeyPress` | [`util/controls`](../include/util/controls.h), [`util/input`](../include/util/input.h) | [Wait](#wait-the-next-key-or-button) |
| does the same, but something blinks or moves meanwhile | `sdkWaitInput` with a time limit, without a gamepad `sdkWaitKeyDown` | the same | [Wait](#wait-the-next-key-or-button) |

The names tell what a function is about:

| Name | Level | Meaning |
|---|---|---|
| `Key` | 1 | A key of the keyboard. The result is a key code, such as `KEY_ENTER` or `'A'` |
| `Gamepad` | 1 | The gamepad alone, keys do not count |
| `Control` | 2 | Poll: the controls of the virtual controller, as bits `CTL_` |
| `Input` | 2 | Wait: the result is a key code as with `Key`, but a button of the gamepad can stand for the key |

## 2. The physical devices

### Keys

The keyboard can be read in two ways:

- **What was typed?** The ROM collects the typed characters in the key buffer, also while the program does something else.
  `KEYGET` takes them from there one by one, with SHIFT, SML and KBII already applied. This is the way for text and numbers.
- **Which key is pressed now?** The functions of `util/input` look at the state of the keys instead. A key typed ahead does
  not count, so it cannot answer a question that the user has not seen yet. This is the way for confirmations.

```c
static const UCHAR choice[] = { 'R', 'Q', KEY_BREAK, KEY_NONE };    // KEY_NONE ends the list

if (sdkWaitKeyPress(choice) == 'R') {       // waits for one of these keys, ignores all others
    restart();
}
if (sdkAskYesNo() == ANSWER_YES) {          // Y, N or BREAK
    clearScores();
}
```

`sdkAskYesNo` returns `ANSWER_BREAK` for BREAK. What it means is up to the program.

`KEYDIRECT` tells which key is held at the moment. It knows only one key at a time. For several at once there are the
controls.

**BREAK** is a key and a latch. As a key it gives `KEY_BREAK`. The latch remembers a press until it is cleared: `BREAKCHK`
asks for it, `sdkWaitKeyRelease` clears it.

### Gamepad

One call at the start of the program looks for the module:

```c
sdkDetectGamepad();                         // from now on the gamepad takes part, if there is one
```

Without this call no function reads the gamepad. The result can be ignored, the SDK remembers it. For buttons and
directions that is all: the virtual controller of section 3 takes the gamepad in, and the rest of the program stays as it
is.

Only a program that needs the sticks and triggers as analog values reads the device itself:

```c
GamepadState pad;

sdkReadGamepad(&pad);
x += pad.leftX - GP_AXIS_MIDDLE;            // the further the stick, the faster
```

Without a gamepad the sticks stand in the middle, and nothing is pressed.

## 3. The virtual controller

### Poll: controls

A game should not ask for keys, but for what the player wants: to the left, shoot. So it declares once which key works
which control:

```c
#define SHOOT       CTL_SOUTH               // the game's own name for the control

static const KeyToControl keys[] = {
    { KEYMTX_4,     CTL_LEFT  },
    { KEYMTX_6,     CTL_RIGHT },
    { KEYMTX_SPACE, SHOOT     },
    { KEYMTX_ENTER, SHOOT     },            // two keys for one control
    { 0 }
};
```

From then on only the controls count:

```c
if (sdkControlsHeld & CTL_LEFT) {           // as long as it is held
    x--;
}
if (sdkControlsDown & SHOOT) {              // once per press
    addShot();
}
```

The controls are named as the buttons of a gamepad, by their position: `CTL_SOUTH` is the lowest of the four buttons on
the right. On the keyboard the names mean nothing, there the table decides. `CTL_EXTRA1` to `CTL_EXTRA5` have no button.
They are for what only the keys do, such as sound on and off.

The controls must be polled in each frame. `sdkFinishFrame` of the layer `game` does this, and so does the engine
`engine2d`. The game only calls `sdkStartControls(keys)` before the first frame. A game with another loop calls
`sdkClearControls` and `sdkPollControls` or `sdkPollControlsFull` itself. It polls as often as it can, because a press between two polls is lost.

**From the gamepad** `sdkPollControls` reads the directions, `CTL_SOUTH`, `CTL_EAST`, `CTL_TL` and `CTL_TR`. The directions
are the D-pad and the left stick. `sdkPollControlsFull` reads `CTL_WEST`, `CTL_NORTH` and `CTL_START` as well, from a second
port. `sdkFinishFrame` and `engine2d` use this one. Each port takes about 0.08 ms, now and then more than 10 ms. A loop of its
own uses only one of the two functions: with both in turn a held `CTL_START` would seem to go down again and again.

**BREAK** has no button. To leave a game with the gamepad too, give a control the same meaning. A game with its own loop
asks for both: `BREAKCHK() || (sdkControlsHeld & CTL_EAST)`. The engine `engine2d` tests BREAK itself, there `gameUpdate`
only has to return `FALSE` for the control.

### Wait: the next key or button

A puzzle or a menu stands still until the player does something. `sdkWaitInput` waits for it, and the result is a key code.
For the gamepad a table says which key a button stands for:

```c
static const GamepadToKey menuButtons[] = {
    { CTL_LEFT,  KEY_LEFT  },
    { CTL_RIGHT, KEY_RIGHT },
    { CTL_SOUTH, KEY_ENTER },
    { CTL_EAST | CTL_START, KEY_BREAK },
    { 0 }
};

switch (sdkWaitInput(NULL, menuButtons, TRUE, WAIT_NO_LIMIT)) {
case KEY_LEFT:                              // cursor key, D-pad or stick
    ...
case 'Q':                                   // each key counts, with or without a button
    ...
}
```

The four parameters do not depend on each other:

| Parameter | Question | Values |
|---|---|---|
| `aKeys` | Which keys count? | A list as for `sdkWaitKeyPress`, `NULL` = every key |
| `aButtons` | Which buttons count, and as which key? | A table as above, `NULL` = no button. The key codes need not be in `aKeys` |
| `aIgnoreHeld` | Does something count that is down already? | `TRUE` = only after it was up. `FALSE` = yes, if it went down since the last wait |
| `aMaxTicks` | How long? | 0 = one look, up to 254 ticks, then the result is `KEY_NONE`. `WAIT_NO_LIMIT` = until something comes |

**`aIgnoreHeld`** is `TRUE` for the first wait after a game, where the player may still hold a button. In a loop of short
waits, while something blinks, it is `FALSE`: then a press between two waits is not lost.

**A page that must not be skipped by accident** waits twice. At first only for what nobody presses in the heat of the game,
then for all that goes on or back:

```c
static const UCHAR goOnKeys[] = { KEY_ENTER, KEY_BREAK, KEY_NONE };
static const GamepadToKey startOnly[] = { { CTL_START, KEY_BREAK }, { 0 } };

key = sdkWaitInput(goOnKeys, startOnly, TRUE, TICKS_PER_SECOND);
if (key == KEY_NONE) {                      // the first second is over
    key = sdkWaitInput(goOnKeys, menuButtons, TRUE, WAIT_NO_LIMIT);
}
```

If the first call gets a list with only `KEY_NONE` and no buttons, keys and buttons have no effect for the first second.

The table `keys` of the controls plays no part here, and `sdkStartControls` is not needed. All buttons of the gamepad can be
used.

A held button counts once, as a held key does. `sdkWaitGamepadHeld` helps to repeat a step while a button is held.
`KEYDIRECT` tells the same for a key.

## 4. Rules for mixing

The ways of input read different sources. Mixed without care, one takes away what the other should get, or a key counts
twice.

| | `KEYGET` | `sdkWaitKeyPress`, `sdkAskYesNo`, `sdkWaitInput` with `aIgnoreHeld` | `sdkGetKeyDown`, `sdkWaitKeyDown`, `sdkWaitInput` without `aIgnoreHeld` | Controls |
|---|---|---|---|---|
| Question | What was typed? | Which key is pressed now? | Which key went down? | Which controls are held, which went down? |
| Source | Key buffer | Key state, `KEYDIRECT` | Key state, `KEYDIRECT` | Key matrix, `KEYSTRB` |
| Key buffer | Used | Cleared | Cleared | Not touched |
| Key down before the call | – | Does not count | Counts once, if all keys were up before | Is held, but not new after `sdkStartControls` |
| Several keys at once | – | No | No | Yes |
| SHIFT, SML, KBII | Converted | Not converted | Not converted | Keys as all others |
| Waiting | No limit, but after about 10 minutes the computer turns itself off | No limit, `sdkWaitInput` as `aMaxTicks` says | None, or up to 255 ticks, about 4 s, `sdkWaitInput` as `aMaxTicks` says | None |

- **Use one way per dialog.** What works on the key state clears the key buffer, and with it what `KEYGET` would read.
- **Leave with `sdkWaitKeyRelease`:** before the program returns to BASIC, and before `KEYGET`. It waits until all keys are
  up and clears the key buffer and BREAK. Otherwise a key of the game shows up in BASIC.
- **After a menu, a page of text or a pause** call `sdkStartControls` again. Then the key that closed the page does not
  shoot in the game.
- **BREAK does not answer ahead either.** The functions of the second column clear the latch when they begin.
- **A key counts once,** whichever function that waits for keys returned it. They share the state and can be mixed. The same
  holds for the buttons.
- **A time limit needs the clock:** `sdkWaitKeyDown`, `sdkWaitInput` and `sdkWaitGamepadHeld` count in ticks of
  1/64 s, so `sdkStartTicks` must run first.
