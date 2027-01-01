# Changelog

## 2.0.0

For realtime games.

- `util/timer`: `sdkStartFrame` and `sdkReadFrameTicks` keep the pace of a program with frames.
- `util/timer`: the program may also lie in slot 1. The header was too strict, the code has not changed.
- `util/controls`: the controls of a game, keyboard and gamepad together. The program gives a
  table of keys and controls and reads which controls are held and which went down, several at once.
  `sdkWaitInput` waits for a key or a button in menus, with a choice of keys and a time limit.
  `sdkWaitGamepadHeld` repeats what a held button does.
  `docs/input.md` tells which way of input is for what. The section on key input of the README has moved there.
  `docs/game-controls.md` recommends which key and button does what in a game.
- `util/gamepad`: finds and reads a gamepad on the bus extension module MEP r4, software v7.1 and up.
- `util/lcd`: `sdkLoadLcdLine` and `sdkLoadLcd` write both LCD drivers in turn, a whole screen takes about half
  the time.
- `util/lcd`: `sdkLoadLcdWindow` writes only some columns of the lines, for programs that change a part of
  the screen.
- `util/sound`: sound effects on the buzzer, written in Hz and ms, one short piece per frame. An event with a
  rank and a background share the buzzer. `sdkPlaySound` plays a whole effect.
- `util/random`: random numbers that follow from a seed.
- New layer `game` for the building blocks of games, on top of the util layer. `docs/game.md` gives an overview.
- `game/sprite`: sprites and masked sprites of any width, 8 dots high or in several strips, at any position in a
  screen buffer and cut off at its edges. `sdkIsBoxOverlapping` tests two bounding boxes.
- `game/scrollring`: a background line that scrolls sideways without moving its data. `sdkIsSpriteHittingRing`
  tests a sprite against it, dot by dot.
- `game/tilemap`: a world of cells, one byte each, with a value for everything outside. `SDK_DRAW_TILE` draws a tile
  into the screen buffer or a scroll ring.
- `game/frame`: `sdkFinishFrame` gives the rest of a frame to the sound and the controls and begins the next one.
- New layer `engine2d`, an engine for realtime games with freely moving objects. The game describes types, groups and
  contacts by tables, `sdkRunEngine2D` runs the frames and calls `gameDraw` and `gameUpdate`. The field may be larger than
  the screen. Objects that need a way of their own move themselves (`OBJECT_SELF_MOVING`). Not part of `PC1600.h`: include `engine2d/engine.h`.
  `docs/engine2d.md` explains how it works.
- `engine2d/breakable`, `engine2d/edges`, `engine2d/spawning`: building blocks for objects that break into pieces, come
  back on the other side or appear by a timetable.
- `engine2d/motion`: `sdkAccelerateObject` for thrust and gravity, `sdkApplyFriction` for objects that roll out,
  `sdkIsGroupAtRest`.
- `engine2d/bouncing`: `sdkMoveBouncing` moves round objects that bounce off each other and off the edges of an area, also
  fast ones, and tells the game each hit.
- `rom/keyboard`: `KEYMTX_` names for all keys of the matrix, for `KEYSTRB`.

## 1.1.0

For games and other programs with a fast screen and a steady pace.

- `util/lcd`: `sdkLoadLcdLine` and `sdkLoadLcd` write screen lines from a buffer of the caller
  directly to the LCD, as `LOADLCD` does, but faster: 25 instead of 36 ms for a whole screen on the
  hardware. `sdkLoadLcd` writes the lines of a mask.
- `util/timer`: `sdkStartTicks`, `sdkStopTicks` and the counter `sdkTicks`, 64 ticks per second on
  user interrupt 2.
- `util/input`: `sdkGetKeyDown` returns a key that went down without waiting, `sdkWaitKeyDown` waits
  for one at most a number of ticks. All functions of the module share one key state, so they can
  be mixed and a key counts once.
- New constants: `LCD_LINE_SIZE`, `LCD_ALL_LINES`, `TICKS_PER_SECOND`, `LCDWK2_NO_IRQ`, the user
  interrupt 2 addresses `USRINT2_MASK`, `USRINT2_BANK`, `USRINT2_ADDR` with `USRINT2_ON` and
  `USRINT_ACTIVE`. New macro `POKE16`.
- README: a util function may replace a ROM routine where a measurement shows a needed gain in
  speed. The key input table covers the new functions.

## 1.0.0

First release.

- ROM layer: one wrapper per documented ROM routine for display, graphics, keyboard, memory, files,
  RAM disk, timer, beep, serial, bank calls and power.
- Util layer: console, input, system, memory, file and format functions on top of the ROM layer.
- `libpc1600.lib` with one object per function, a program links only what it uses.
- Startup code `crt0.s`, host tool `makePC1600`, build rules `mk/pc1600.mk`.
- Test suite in the emulator.
