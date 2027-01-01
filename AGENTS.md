# AGENTS.md

Guidance for AI coding agents in this repository. Humans start with `README.md`.

## What this is

C development for the SHARP PC-1600, a Z80 pocket computer from 1986: the SDK (`sdk/`), programs
built with it (`projects/`), a headless emulator for the tests (`emu/`) and the system documentation
(`docs/curated/`).

| Path | Content |
|------|---------|
| `sdk/` | `libpc1600.lib` (layers `rom`, `util`, `game`, `engine2d`), `crt0.s`, host tool `makePC1600`, `mk/pc1600.mk`, test suite |
| `projects/sramtest/` | `SRAMTEST.BIN`, test of a RAM module in slot S2 |
| `projects/fbrowse/` | `FB.BIN`, `FBD.BIN`, two-pane file browser, the sample application of the SDK |
| `projects/blockdude/` | `BLOCKDUD.BIN`, the puzzle game Block Dude, sample of a game with the SDK |
| `projects/moon/` | `MOON.BIN`, the side scroller Moon Rover, sample of a realtime game on the layers `util` and `game` |
| `projects/kuiper/` | `KUIPER.BIN`, the space shooter Kuiper Belt, sample of a game on `engine2d` described by tables |
| `projects/pool/` | `POOL.BIN`, the pool game Solo Pool, sample of the block `bouncing` of `engine2d` |
| `projects/gpadtest/` | `GPADTEST.BIN`, gamepad test on a MEP r4 module, reference for the use of the gamepad |
| `emu/` | `build.sh` fetches and builds the emulator Calc-U-1600 into `emu/src/`, neutral memory cards |
| `docs/curated/` | System documentation: memory map, ports, system RAM, entry points, IOCS, file formats, BASIC |

## Facts first

The PC-1600 is barely covered by public training data. Do not answer from memory: take addresses,
ports, registers, entry points and data formats from `docs/curated/`, starting with its `README.md`.
Its markers tell how certain a statement is: no marker = documented by SHARP, `[SH]` = German
Systemhandbuch only, `[ROM]` = confirmed in the ROM, `[OBS]` = observed in a test run, `[OPEN]` and
`[CONFLICT]` = not settled. Say so when a fact you need is not there, do not guess it.

## Toolchain

SDCC 4.2.0 for Z80, exactly this version: others generate different code. Plus make, a host C compiler,
Python 3 with `emu/requirements.txt`, and for the emulator git, curl, g++, cmake, ninja. The dev container
in `.devcontainer/` has all of it.

## Build and test

```sh
emu/build.sh                               # once: fetch and build the emulator, needs network
export CALCU="$PWD/emu/src/build/tools/library/harness/cli/calcu"    # not in the dev container
make -C projects/fbrowse                   # a program and the SDK
python3 -m pytest sdk/test -n auto         # the SDK suite, builds its stubs itself
python3 -m pytest projects/fbrowse/test -n auto    # a program suite
```

- Each program's `README.md` names its suite and when to run it.
- Run each suite in its own pytest call. Each has its own `conftest.py` and `pytest.ini`, a common call
  mixes them up.
- After a change to the SDK run the SDK suite, then the suites of the programs.
- A suite stops at once if a program is older than its sources: run `make` first.
- A pass proves the software against the emulator. Hardware behaviour is confirmed on hardware only.

## Rules

- Before changing the SDK read `sdk/README.md`: layers, names, error model, link granularity.
  `sdk/docs/` explains input, the layout of the controls, the building blocks of games and the engine.
  Each ROM wrapper covers one documented ROM routine and carries its name.
- The SDK and `docs/curated/` name no program, neither by name nor by path. Programs build on them, never
  the other way round.
- A project with its own `LICENSE` may exclude content from the MIT License. Read it before you copy
  anything from that project, and never relicense excluded content.
- Programs do not refer to each other. Code moves from a program into the SDK when it is clearly general
  or a second program needs it.
- Code and tests do not cite requirement IDs or sections of design documents. A comment states the reason
  in its own words where the code is not obvious.
- Each program has `VERSION` and `CHANGELOG.md`. Built programs (`.BIN`) are not committed, they are release
  assets. Test data under `test/s3/` is byte exact (CR LF and `&1A` in `.BAS` files).
- Files are English.
