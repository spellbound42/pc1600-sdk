# pool

Solo Pool for the SHARP PC-1600, a pool game for one player in C with the SDK. All five balls have to go down with as few
shots as possible. No RAM extension needed.

## Use

The manual describes the screen, the keys, the gamepad on a MEP r4 and the rules: [English](docs/solopool.pdf),
[German](docs/solopool_DE.pdf).

## Structure

`main.c` is the whole program and a sample for objects that move themselves. The engine is `engine2d` of the SDK. Its
building block `bouncing` moves the balls and lets them bounce off each other and off the cushions. The game adds the
table with its pockets, the aim, the friction, the sounds and the rules. See `sdk/docs/engine2d.md`.

`title.txt` is the title picture, drawn as text with `.` and `#`. At each change `make` packs it into C data by
`packtitle.py`.

## Build and test

`make` builds `POOL.BIN` and the SDK; `BLOAD` loads it to `&C0C5` and starts it.

The tests run in the emulator from `/emu`, which needs `emu/build.sh` once:

```sh
python3 -m pytest projects/pool -n auto
```

Run them after changes to the program or the SDK.

The manual is Markdown, built in `docs/` with pandoc and WeasyPrint:

```sh
pandoc solopool.md -s --css manual.css --metadata lang=en --metadata pagetitle="Solo Pool" --variable author-meta=spellbound -o solopool.html
weasyprint solopool.html solopool.pdf
pandoc solopool_DE.md -s --css manual.css --metadata lang=de --metadata pagetitle="Solo Pool" --variable author-meta=spellbound -o solopool_DE.html
weasyprint solopool_DE.html solopool_DE.pdf
```

The pictures in `docs/images` come from the emulator. `test/make_screenshots.py` makes them again (needs Pillow), it is not
part of the suite:

```sh
cd projects/pool/test && python3 -m pytest make_screenshots.py -p no:xdist
```

## Documents

- `design.md`: rules, table, movement, controls and sounds
