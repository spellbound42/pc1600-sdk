# PC-1600 SDK

C development for the SHARP PC-1600 with SDCC 4.2.0: a library for the ROM and beyond, startup code,
build rules, automated tests in an emulator, three sample programs, and a curated system documentation that
brings together what is known about the machine.

## Download

Three programs written in C with this SDK, ready to use. Each has its own releases, their source code
and tests are in this repository:

| Program | Download | Source |
|---------|----------|--------|
| `SRAMTEST.BIN`: non invasive test of a RAM module in S2 | [sramtest releases](https://github.com/spellbound42/pc1600-sdk/releases?q=sramtest&expanded=true) | [`projects/sramtest/`](projects/sramtest/) |
| `FB.BIN`, `FBD.BIN`: two-pane file browser for S2, S3 and X | [fbrowse releases](https://github.com/spellbound42/pc1600-sdk/releases?q=fbrowse&expanded=true) | [`projects/fbrowse/`](projects/fbrowse/) |
| `BLOCKDUD.BIN`: the puzzle game Block Dude | [blockdude releases](https://github.com/spellbound42/pc1600-sdk/releases?q=blockdude&expanded=true) | [`projects/blockdude/`](projects/blockdude/) |

Take the newest release of the program and download the zip under "Assets". It holds the program, its
manual as PDF and the license. How to start a program is described in its manual.

The SDK has releases of its own, tagged `sdk-v<version>`: [sdk releases](https://github.com/spellbound42/pc1600-sdk/releases?q=sdk&expanded=true).
All releases: [spellbound42/pc1600-sdk/releases](https://github.com/spellbound42/pc1600-sdk/releases).

## The system documentation

[`docs/curated/`](docs/curated/README.md) is a knowledge base of the PC-1600 for assembler and C
programmers, and probably the most complete one in a single place.

The knowledge about this machine is spread over the SHARP Technical Reference, the German
Systemhandbuch, the Service Manual and community papers. The sources overlap, contradict each other
here and there, and leave gaps. The curated documentation condenses them into 14 topic files:

- more than 200 entry points of the ROM, each linked to its detailed description
- more than 400 addresses of the system RAM, sorted by address
- the I/O ports with their bits, the memory map, banks, slots and module headers
- the IOCS for display, keyboard, files, floppy, RS-232C, printer, cassette, timer and sound
- file formats, the RAM disk, the BASIC interface and its token codes, reset and boot

Every statement cites its source. Where the sources disagree, both are given, and more than 120
findings are checked against the ROM itself and marked as such. Results from test runs on the emulator
and the hardware are marked too, open questions are named as open. You can see at each place how certain
a statement is.

For an AI agent this documentation is what makes development on the PC-1600 possible at all: the
machine is barely covered by public training data, and with these files an agent works from facts
instead of guesses.

## Content

| Path | Content |
|------|---------|
| [`sdk/`](sdk/README.md) | Library `libpc1600.lib` (ROM layer and util layer), startup code, host tool `makePC1600`, build rules, test suite |
| [`projects/sramtest/`](projects/sramtest/README.md) | `SRAMTEST.BIN`, non invasive test of RAM modules of 32 KB and more in S2 |
| [`projects/fbrowse/`](projects/fbrowse/README.md) | `FB.BIN`, file browser, the sample application of the SDK |
| [`projects/blockdude/`](projects/blockdude/README.md) | `BLOCKDUD.BIN`, the puzzle game Block Dude: fast screen output, ticks and key input for games |
| [`emu/`](emu/README.md) | Fetches and builds the headless emulator for the test suites |
| [`docs/curated/`](docs/curated/README.md) | The system documentation |

## Getting started

To build programs you need SDCC 4.2.0 (exactly this version), make and a C compiler for the host.
The test suites also need git, curl, g++, cmake, ninja, python3 and the packages in
`emu/requirements.txt`. The dev container in [`.devcontainer/`](.devcontainer/) has all of it: open the
repository in VS Code and choose "Reopen in Container".

```sh
emu/build.sh                                   # once: fetch and build the emulator
export CALCU="$PWD/emu/src/build/tools/library/harness/cli/calcu"    # not in the dev container
make -C projects/fbrowse                       # build FB.BIN and FBD.BIN, and the SDK
python3 -m pytest projects/fbrowse/test -n auto    # run its tests in the emulator
```

Your own program: see "Use in a project" in [`sdk/README.md`](sdk/README.md).

AI coding agents find their guidance in [`AGENTS.md`](AGENTS.md).

## Credits

The tests run on [Calc-U-1600](https://github.com/tinue/calc-u) by Martin Erzberger (GPL-3.0), a
PC-1600 emulator, and its pytest driver from [Calc-U-SDK](https://github.com/tinue/Calc-U-SDK). `emu/build.sh`
fetches the emulator, `emu/requirements.txt` names the driver, neither is part of this repository. Calc-U-SDK also has
commented ROM listings and a debugger for assembler programs, see
["Calc-U-SDK" in `emu/README.md`](emu/README.md#calc-u-sdk).

## License

MIT, see [`LICENSE`](LICENSE). A project with its own `LICENSE` may exclude parts of its content from
the MIT License, its `LICENSE` names them.

SHARP and PC-1600 are trademarks of SHARP Corporation. This project is not affiliated with SHARP.
