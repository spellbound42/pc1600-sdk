# Changelog

## 1.0.0

First release.

- ROM layer: one wrapper per documented ROM routine for display, graphics, keyboard, memory, files,
  RAM disk, timer, beep, serial, bank calls and power.
- Util layer: console, input, system, memory, file and format functions on top of the ROM layer.
- `libpc1600.lib` with one object per function, a program links only what it uses.
- Startup code `crt0.s`, host tool `makePC1600`, build rules `mk/pc1600.mk`.
- Test suite in the emulator.
