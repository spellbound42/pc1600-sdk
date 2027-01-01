# moon

MOON ROVER for the SHARP PC-1600, a side scroller in C with the SDK. A rover drives from station to
station over a moon with craters and rocks, jumps and shoots at drifters that drop bombs. 16 levels.

## Use

The manual describes the screens, the keys, the gamepad on a MEP r4 and the rules: [English](docs/moonrover.pdf),
[German](docs/moonrover_DE.pdf).

## Build and test

`make` builds `MOON.BIN` and the SDK; `BLOAD` loads it to `&80C5` and starts it. It needs a RAM module of 16 KB or
more in slot 1. The station and
the title picture are packed from `station.txt` and `title.txt` into C data during the build. Both files
are dots to draw on.

The tests run in the emulator from `/emu`, which needs `emu/build.sh` once. Run them after each change
here and after changes to the SDK:

```sh
python3 -m pytest projects/moon/test -n auto
```

They stop at once if the binary is older than its sources or if code and data overlap.

The manual is Markdown, built in `docs/` with pandoc and WeasyPrint:

```sh
pandoc moonrover.md -s --css manual.css --metadata lang=en --metadata pagetitle="Moon Rover" --variable author-meta=spellbound -o moonrover.html
weasyprint moonrover.html moonrover.pdf
pandoc moonrover_DE.md -s --css manual.css --metadata lang=de --metadata pagetitle="Moon Rover" --variable author-meta=spellbound -o moonrover_DE.html
weasyprint moonrover_DE.html moonrover_DE.pdf
```

The screenshots in `docs/images` come from the emulator. `test/make_screenshots.py` makes them
again (needs Pillow), it is not part of the suite:

```sh
cd projects/moon/test && python3 -m pytest make_screenshots.py -p no:xdist
```

## Autopilot

`test/pilot.py` looks for a drive through each level without a crash and records it in `test/drives/`.
It plans with the rules of the game in Python (`test/model.py`). `test_levels.py` repeats the recorded
drives in the emulator, so it shows that each level can be done and that model and game agree.

After a change to a level or to a rule of the game, record again. One level takes some seconds, all
levels take some minutes:

```sh
python3 projects/moon/test/pilot.py 12
```

## Documents

- `design.md`: rules, controls, levels and drifters
