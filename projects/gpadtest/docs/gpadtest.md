# SHARP PC-1600 Gamepad Test "GPADTEST" [(by spellbound)]{.by}

Shows the state of a gamepad on the MEP r4 bus extension module

`GPADTEST.BIN` shows both sticks, the analog triggers, the D-pad, the buttons and the digital joystick
of a gamepad, as the controller properties of a desktop system do. It needs a MEP r4 with software 7.1 or
newer and a gamepad paired with it.

> **IMPORTANT**
>
> Loading `GPADTEST.BIN` overwrites the memory from `&D000`. Make sure that a BASIC program in memory
> does not reach it.

## Use

1. Load it with `BLOAD"__:GPADTEST.BIN"`.
2. Start it with `CALL &D000`.
3. Use the gamepad: the screen follows it.
4. End it with BREAK on the PC-1600. All buttons of the gamepad stay free for the test.

Without a MEP r4 with software 7.1 or newer the program shows `No gamepad ports found.`, any key ends it.
A gamepad switched on later, or switched off and on, is shown again as soon as the module finds it.

## Screen

::: shots
![At rest](images/idle.png)

![In use](images/active.png)
:::

| Part | Shows |
|------|-------|
| Circles | Left and right stick: the cross marks the middle, the box the position |
| Bars | Analog triggers, filled from below as far as pressed |
| Left diamond of boxes | D-pad |
| Right diamond of boxes | The four buttons |
| `TL`, `TR`, `START` | Shoulder buttons and start button |
| `DIGITAL` | Digital joystick of simple games: D-pad and left stick together, four buttons |

A box is filled while its button is pressed.
