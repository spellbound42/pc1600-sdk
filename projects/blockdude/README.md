# blockdude

Block Dude for the SHARP PC-1600, a port of the puzzle game by Brandon Sterner, in C with the SDK.
The player carries blocks to build steps and reaches the door of each of the 15 levels.

## Use

The manual describes the rules, the screens, the keys and the gamepad on a MEP r4: [English](docs/blockdude.pdf),
[German](docs/blockdude_DE.pdf).

## Build and test

`make` builds `BLOCKDUD.BIN` and the SDK; `BLOAD` loads it to `&C0C5` and starts it. The levels
in `levels/` are packed into C data by `packlevels.py` during the build.

The tests run in the emulator from `/emu`, which needs `emu/build.sh` once:

```sh
python3 -m pytest projects/blockdude/test -n auto
```

The tests stop at once if the binary is older than its sources or if code and data overlap.

The manual is Markdown, built in `docs/` with pandoc and WeasyPrint:

```sh
pandoc blockdude.md -s --css manual.css --metadata lang=en --metadata pagetitle="Block Dude" --variable author-meta=spellbound -o blockdude.html
weasyprint blockdude.html blockdude.pdf
pandoc blockdude_DE.md -s --css manual.css --css blockdude_DE.css --metadata lang=de --metadata pagetitle="Block Dude" --variable author-meta=spellbound -o blockdude_DE.html
weasyprint blockdude_DE.html blockdude_DE.pdf
```

The screenshots in `docs/images` come from the emulator. `test/make_screenshots.py` makes them
again (needs Pillow), it is not part of the suite:

```sh
cd projects/blockdude/test && python3 -m pytest make_screenshots.py -p no:xdist
```

## Documents

- `design.md`: rules, levels, display, controls, screens and the differences from the original

## Credits

Original game: Brandon Sterner (Detached Solutions), after Block-Man 1 by Soleau Software. Port to the
PC-1600: spellbound.

## License

MIT, except the level layouts, which stay with the creators of the original game: see
[`LICENSE`](LICENSE).
