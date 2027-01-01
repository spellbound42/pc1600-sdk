# kuiper

KUIPER BELT for the SHARP PC-1600, a realtime arcade game in C with the SDK. A ship crosses the Kuiper belt from Neptune
out to Eris, between drifting asteroids of stone, ice and iron, saucers and hunters. 5 stages, no RAM extension needed.

## Use

The manual describes the screens, the keys, the gamepad on a MEP r4 and the rules: [English](docs/kuiperbelt.pdf),
[German](docs/kuiperbelt_DE.pdf).

## Structure

The game is a sample for the engine `engine2d` of the SDK, see `sdk/docs/engine2d.md`: most of it is described by tables.

| File | Content |
|---|---|
| `main.c` | The tables: types of objects, groups, contacts and what appears when. After them what no table describes: steering, aiming, the waves and the lives |
| `journey.c` | The five stages with their waves. To make the game easier or harder, begin here |
| `screens.c` | The screens that wait for a key |
| `effects.c` | The sounds |
| `sprites.txt` | The pictures of the objects, drawn as text with `.` and `#` |
| `title.txt` | The title picture, drawn the same way |

At each change `make` packs the two text files into C data, by `packsprites.py` and `packtitle.py`.

## Build and test

`make` builds `KUIPER.BIN` and the SDK; `BLOAD` loads it to `&C0C5` and starts it.

The tests run in the emulator from `/emu`, which needs `emu/build.sh` once. Run them after each change here and after
changes to the SDK:

```sh
python3 -m pytest projects/kuiper -n auto
```

They stop at once if the binary is older than its sources or if code and data overlap.

The manual is Markdown, built in `docs/` with pandoc and WeasyPrint:

```sh
pandoc kuiperbelt.md -s --css manual.css --metadata lang=en --metadata pagetitle="Kuiper Belt" --variable author-meta=spellbound -o kuiperbelt.html
weasyprint kuiperbelt.html kuiperbelt.pdf
pandoc kuiperbelt_DE.md -s --css manual.css --metadata lang=de --metadata pagetitle="Kuiper Belt" --variable author-meta=spellbound -o kuiperbelt_DE.html
weasyprint kuiperbelt_DE.html kuiperbelt_DE.pdf
```

The pictures in `docs/images` come from the emulator and from `sprites.txt`. `test/make_screenshots.py` makes them again
(needs Pillow), it is not part of the suite:

```sh
cd projects/kuiper/test && python3 -m pytest make_screenshots.py -p no:xdist
```

## Documents

- `design.md`: journey, rules, controls and screens
