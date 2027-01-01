# GPADTEST – design

## Goal

`GPADTEST.BIN` shows the state of a gamepad on the PC-1600, like the controller properties of a desktop
system. It is a lean reference for the use of the gamepad in own programs, in C with the SDK.

The gamepad is connected to the MEP r4 bus extension module, which gives its state through ports. This
needs the module software 7.1 or newer.

## Gamepad ports

Detection and reading come from the SDK, `util/gamepad`. Its header describes the ports, their values and the
names of the buttons.

## Program flow

1. Detection. If it fails: a message tells that a MEP r4 with software 7.1 or newer is needed, any key
   ends the program.
2. The background picture is drawn once: circles, frames of the bars and of the toggles, labels.
3. Loop: read the ports and draw a new frame when one of them changed, until BREAK on the PC-1600 is
   pressed. The gamepad has
   no button to end, so all its buttons stay free for the test.

The port `&92` is shown as a row of its 8 bits. It has a logic of its own in the module: the D-pad has
priority over the left stick, and the stick sets a direction only from half of its way on, with a lower
threshold back. The other ports do not show this.

## Screen

156 × 32 dots, as the emulator shows it (left stick up and right, D-pad down, TL, START and the right
button of the diamond pressed):

![Screen in use](docs/images/active.png)

- **Sticks:** circles of 31 dots diameter at the left and right edge. Marker: a 3 × 3 box. One step of
  the axis is 2 dots, so 1–15 covers −14 … +14 dots around the middle. A cross of 4 dots marks the middle.
- **Triggers:** frames of 5 × 32 dots next to the circles, filled from below, 2 dots per step (30 dots for
  15 steps). No labels: there is no room, and the place tells which is which.
- **D-pad and buttons:** a diamond of four boxes of 5 × 5 dots each, the D-pad at the left, SOUTH, EAST,
  WEST, NORTH at the right.
- **TL, TR, START:** boxes of 9 × 4 dots. TL and TR at the top next to the bars, labelled on their inner
  side, START in the middle below its label.
- **Port `&92`:** a row of 8 boxes of 3 × 4 dots, b0 at the left, labelled `DIGITAL`. Label and row
  together stand in the middle between the bars, 2 dots apart.
- A box is filled when pressed or set, else only its frame is drawn.
- Labels in a font of 3 × 5 dots, capitals only, with the letters needed. The coordinates are in the code.

## Drawing

Latency matters here, so the program draws into a screen buffer of its own and writes it to the LCD
directly, not with the graphics routines of the ROM.

- Screen buffer: 156 × 4 bytes, ordered like the LCD lines.
- Background buffer: circles, frames and labels, drawn once at the start with small routines of the
  program. A fixed picture in the BIN would cost 624 bytes.
- A frame: copy the background into the screen buffer, draw the moving parts into it (markers, fill
  levels, toggles), write it with `sdkLoadLcd`. A full screen takes about 25–30 ms. No half drawn frame
  is ever seen, so nothing flickers.
- Only if needed: write only the changed LCD lines with `sdkLoadLcdLine`.

The drawing routines stay in `main.c`.

## Tests

The emulator has no MEP r4 and no gamepad ports. So the suite checks:

- Without the module: the message, any key ends.
- With a replaced reading of the ports: the screen for chosen states (sticks at the edges and in the
  middle, triggers, each button), checked by the LCD content.

After loading, the suite overwrites the start of `sdkDetectGamepad` and `sdkReadGamepad` in the emulator's memory,
the BIN stays unchanged: the first returns `TRUE`, the second copies a state from a table in free RAM
behind the data, which the tests write. Then it checks the dots of the LCD. So the suite covers `main.c`.
The SDK suite covers the gamepad module, the real ports are tested on the device. Before the run the suite checks what the replacement
relies on: a current build, the layout of `GamepadState`, the pointer passed in HL, the room for the code
written over `sdkReadGamepad` and for the table.

On the device: DS4 over Bluetooth, all inputs once, gamepad switched off and on while the program runs.
Atari CX40+ Wireless over its USB dongle: it reports as a gamepad, its stick as digital axes, its one
button as SOUTH.
