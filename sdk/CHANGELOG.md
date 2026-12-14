# Changelog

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
