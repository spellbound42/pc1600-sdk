# sramtest

`SRAMTEST.BIN` is a non invasive test of a RAM module in S2, 32 KB and up. It checks capacity, address lines and
each cell with `00`, `55`, `AA`, `FF`. Each cell gets its value back, so the module stays usable. It stops at the
first fault.

## Use

The manual describes loading, start and the outputs: [English](docs/sramtest.pdf).

## Build and test

`make` builds the program and the SDK. The tests run in the emulator from `/emu`, which needs `emu/build.sh` once:

```sh
python3 -m pytest projects/sramtest -n auto
```

Run them after changes to the program or the SDK. They cover the program against a card without faults. The
fault outputs need a faulty real module.

The manual is Markdown, built in `docs/` with pandoc and WeasyPrint:

```sh
pandoc sramtest.md -s --css manual.css --metadata lang=en --metadata pagetitle="SRAMTEST Manual" --variable author-meta=spellbound -o sramtest.html
weasyprint sramtest.html sramtest.pdf
```
