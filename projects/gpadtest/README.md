# gpadtest

`GPADTEST.BIN` shows the state of a gamepad on the MEP r4 bus extension module, software 7.1 or newer: both sticks,
the analog triggers, D-pad, buttons and the bits of the joystick port. It is a lean reference for the use of the
gamepad in own programs. Design: [design.md](design.md).

## Use

The manual describes loading, start and the screen: [English](docs/gpadtest.pdf).

## Build and test

`make` builds the program and the SDK. The tests run in the emulator from `/emu`, which needs `emu/build.sh` once:

```sh
python3 -m pytest projects/gpadtest -n auto
```

Run them after changes to the program or the SDK. The emulator has no gamepad ports: the tests replace the reading
of the ports and check the screen. The ports themselves need the device.

The screenshots of the manual come from the emulator, in this folder:

```sh
python3 -m pytest make_screenshots.py -p no:xdist
```

The manual is Markdown, built in `docs/` with pandoc and WeasyPrint:

```sh
pandoc gpadtest.md -s --css manual.css --metadata lang=en --metadata pagetitle="GPADTEST Manual" --variable author-meta=spellbound -o gpadtest.html
weasyprint gpadtest.html gpadtest.pdf
```
