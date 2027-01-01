# fbrowse

FB is a file browser for the SHARP PC-1600, in the style of a two-pane file manager, reduced to
the 26 × 4 character display. It copies, deletes and renames files on S2, S3 (MEP module) and X
(CE-1600F). It is also the sample application of the PC-1600 SDK.

## Use

The manual describes both variants `FB.BIN` and `FBD.BIN`, the keys, the menus and the messages:
[English](docs/fbrowse.pdf), [German](docs/fbrowse_DE.pdf).

## Build and test

`make` builds the program and the SDK. The tests run in the emulator from `/emu`, which needs
`emu/build.sh` once:

```sh
python3 -m pytest projects/fbrowse/test -n auto
```

Each test runs for both variants. The tests stop at once if a binary is older than its sources
or if code and data overlap. Each test is a short operating story: prepare the devices, press keys, check the
result. It checks whole LCD lines as text, and the files on S3 directly in the host folder.

The emulator's S3 behaves like the MEP r4, for example the root prompt `S3:>`. The MEP r3 differs
(root `S3:/>`) and is covered by tests on the hardware only.

The manual is Markdown, built in `docs/` with pandoc and WeasyPrint:

```sh
pandoc fbrowse.md -s --css manual.css --metadata lang=en --metadata pagetitle="FB Manual" --variable author-meta=spellbound -o fbrowse.html
weasyprint fbrowse.html fbrowse.pdf
pandoc fbrowse_DE.md -s --css manual.css --css fbrowse_DE.css --metadata lang=de --metadata pagetitle="FB Handbuch" --variable author-meta=spellbound -o fbrowse_DE.html
weasyprint fbrowse_DE.html fbrowse_DE.pdf
```

The screenshots in `docs/images` come from the emulator. `test/make_screenshots.py` makes them
again (needs Pillow), it is not part of the suite:

```sh
cd projects/fbrowse/test && python3 -m pytest make_screenshots.py -p no:xdist
```

## Documents

- `requirements.md`: what FB does
- `architecture.md`: how it works
