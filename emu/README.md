# emu — PC-1600 emulator

Headless PC-1600 for tests and development of any program in this repository. It is the harness program
`calcu` of [Calc-U-1600](https://github.com/tinue/calc-u) by Martin Erzberger (GPL-3.0), in the release from
`VERSION`. Its source stays out of this repository, `build.sh` fetches and builds it. The pytest driver is the
package `calcu-testkit` of [Calc-U-SDK](https://github.com/tinue/Calc-U-SDK), in the version from `requirements.txt`.

| File | Content |
|------|---------|
| `VERSION` | calc-u release tag that `build.sh` builds, the tested default (Calc-U-1600 1.0.0) |
| `build.sh` | Fetches the checkout, adds the ROMs, builds `calcu` |
| `cards/` | Neutral memory modules, templates for all projects |
| `requirements.txt` | Python packages for the test suites, with the test driver |
| `src/` | The calc-u checkout and its build, generated, ignored by git |

## Rules

- Do not modify `src/`. Change `VERSION` instead.
- `calcu-testkit` in `requirements.txt` is the dependency: it sets the version of the harness protocol the emulator
  must speak, now 1.0. `VERSION` is only the default, any Calc-U-1600 with a fitting protocol works, see "Protocol".
- Test a program here before asking for a run on the hardware.
- A pass proves the software against a model. Hardware behaviour stays confirmed on real hardware only.
- Tests and cards of a project stay in that project. Only neutral parts belong here.

## Build

```sh
python3 -m pip install -r emu/requirements.txt
emu/build.sh
export CALCU="$PWD/emu/src/build/tools/library/harness/cli/calcu"
```

The driver finds `calcu` by the environment variable `CALCU`. The dev container installs the packages and sets
`CALCU` itself, there only `emu/build.sh` is left. Rebuild the container after a change of
`requirements.txt`.

Needs git, curl, g++, cmake, ninja, python3 and network (`github.com`, `raw.githubusercontent.com`,
`release-assets.githubusercontent.com`) for the first build, about 90 seconds. Afterwards it runs offline.
To update, change `VERSION` and run it again.

`calcu` starts only with the full ROM set of all models and checks the md5 of each image. `build.sh` gets the
set with upstream `src/products/calc-u-1600/roms/fetch_roms.sh`. Provenance and licensing of the images are
in `roms/README.md` there.

## Protocol

Driver and emulator talk over the
[harness protocol](https://github.com/tinue/calc-u/blob/calc-u-1600-v1.0.0/docs/formats/harness.md), which has a version of its
own, independent of their releases. The driver checks it when a test starts the emulator:

| Protocol of the emulator | Result |
|--------------------------|--------|
| Same major version, same or higher minor version | Runs |
| Lower minor version, other major version, or none | The test fails, the message names the side to update |

Another emulator than the one from `build.sh`: set `CALCU` to its `calcu`. With `CALCU` unset the driver takes an
installed Calc-U-1600. The protocol does not cover how exactly the PC-1600 is emulated, so repeat a test that fails
only there with the default.

Calc-U-1600 1.0.0 and Calc-U-SDK 1.0.0 speak protocol 1.0. Their pre-releases speak 0.9 or none, 0.9 and 1.0 refuse
each other.

## Calc-U-SDK

The test suites need only the Testkit of Calc-U-SDK, and `pip install -r emu/requirements.txt` gets it from GitHub. Get
Calc-U-SDK itself if you also want one of these:

| You want | Get |
|----------|-----|
| ROM names and the commented ROM listings, to read and search | Clone or zip |
| To read or change the Testkit, or to install it without git | Clone or zip |
| `cuasm`, the assembler, on the command line | Clone or zip, then `install.sh` |
| To debug assembler programs in VS Code | `.vsix` |

Clone and zip hold the same files. The clone is updated with git, the zip needs no git to download. Take version 1.0.0,
the one in `requirements.txt`. Keep it outside this repository.

### Clone the repository

```sh
git clone --branch v1.0.0 https://github.com/tinue/Calc-U-SDK.git ~/Calc-U-SDK
```

To change to another release later: `git -C ~/Calc-U-SDK fetch --tags`, then `git -C ~/Calc-U-SDK checkout <tag>`.
Change `requirements.txt` with it.

### Download from the release page

The [release 1.0.0](https://github.com/tinue/Calc-U-SDK/releases/tag/v1.0.0) has two files under "Assets". Each works
without the other:

| Asset | Content |
|-------|---------|
| `Calc-U-SDK-1.0.0.zip` | The files of the clone: Testkit, ROM listings, include files, templates, manuals, `install.sh`. No built programs |
| `calcu-debug-1.0.0.vsix` | The VS Code extension Calc-U Debugger, with its own assembler, include files and ROM listings |

"Source code (zip)" and "(tar.gz)", which GitHub adds, are not needed.

The zip, unpacked to the same folder as the clone:

```sh
curl -fLO https://github.com/tinue/Calc-U-SDK/releases/download/v1.0.0/Calc-U-SDK-1.0.0.zip
unzip -q Calc-U-SDK-1.0.0.zip
mv Calc-U-SDK-1.0.0 ~/Calc-U-SDK
```

The extension, without unpacking it:

```sh
curl -fLO https://github.com/tinue/Calc-U-SDK/releases/download/v1.0.0/calcu-debug-1.0.0.vsix
code --install-extension calcu-debug-1.0.0.vsix
```

### Use the clone or the unpacked zip

**ROM names and listings** are in `machines/pc1600/`, ready to read:

| Path | Content |
|------|---------|
| `include/PC1600.inc` | Names and addresses that are the same in both ROM versions |
| `include/PC1600-NEW.inc`, `PC1600-OLD.inc` | Names and addresses of one ROM version |
| `disasm/new/`, `disasm/old/` | The commented listing of each ROM bank, `new` is the version `docs/curated/` refers to |
| `disasm/ce1600p/` | The ROMs of the CE-1600P |

```sh
grep -rnw BANKCAL ~/Calc-U-SDK/machines/pc1600/include/PC1600.inc ~/Calc-U-SDK/machines/pc1600/disasm/new/
```

The include files are for `cuasm`, SDCC does not read them.

**The Testkit** from this folder instead of GitHub, the other packages as before:

```sh
grep -v '^calcu-testkit' emu/requirements.txt | python3 -m pip install -r /dev/stdin ~/Calc-U-SDK/python
```

Run it again after a change of the Testkit. `python3 -m pip freeze` shows which one is installed: the line
`calcu-testkit @` ends in a `file://` path or in the GitHub address. In the dev container add
`--break-system-packages` after `install`.

**The assembler** `cuasm` is built or downloaded by the installer, into `toolchain/bin/`:

```sh
~/Calc-U-SDK/install.sh --tools-only
~/Calc-U-SDK/toolchain/bin/cuasm --version
```

It needs curl, git, python3 and network. Without `--tools-only` it also installs the extension into VS Code. The
programs in this repository are built with SDCC and do not need `cuasm`.

### Use the debugger

It debugs programs written for `cuasm` in the app Calc-U-1600 1.0.0 or later, not in the `calcu` from `build.sh`. It
has no source view for C: it reads the debug info of `cuasm` only, SDCC writes none. The
[Calc-U Debugger Manual](https://github.com/tinue/Calc-U-SDK/blob/v1.0.0/docs/debugger/manual.md) describes the setup
and the first program.

## A test project

The guide is the [Calc-U Testkit Manual](https://github.com/tinue/Calc-U-SDK/blob/v1.0.0/docs/testkit/manual.md):
setup, fixture `make_machine`, steps, reads, paths. In this repository a test project needs two files, with paths
relative to its own folder:

`pytest.ini`

```ini
[pytest]
addopts = -p no:cacheprovider
calcu_paths =
    cards = ../../emu/cards
```

`conftest.py`

```python
pytest_plugins = ["calcu_testkit"]
```

```python
def test_answer(make_machine):
    machine = make_machine(slot_2="$cards/ram-1m.module.yaml").type('PRINT "=";6*7')
    assert "= 42" in machine.lcd
```

A report of each run comes from the driver: name a folder with `calcu_report = reports` (and
`calcu_report_title = …`) in `pytest.ini`, add own lines with the hook `pytest_calcu_report_facts(config)`
in `conftest.py`, see "Write a report of each run" in the guide.

Run with `python3 -m pytest -n auto` in the project folder, `uv` is not needed. Each machine works in a folder
of its own, so tests run in parallel. Prefer checks on memory (`peek`, `expect_memory`) or the card image
(`card(2)`) over the display.

Traps:

- A fresh PC-1600 is in RUN mode. `NEW0` and `LIST` need PRO, `RUN` needs RUN mode, `ERROR 26` shows the wrong
  mode.
- `expect` also matches the echo of the typed line. Print a marker for short values, `PRINT "=";PEEK &F02C`
  and `expect("= 2")`, or use `not_expect`.
- The ROM writes bank 0 of a RAM module in S2 at power on, a fresh `card(2)` is not blank there.
- `INIT"S2:"` formats up to 256K, larger modules give `ERROR 103`.
- `.BAS` files need CR LF and the end byte `&1A`.

## Cards

| Card | Module |
|------|--------|
| `ram-256k`, `ram-512k`, `ram-1m` | Vertically banked RAM for S2, blank, mirrors lower banks above its capacity |
| `rom-32k` | 32 KB ROM for S1 or S2, every byte `&55`: differs from an empty slot, `MEMORYCHK` reports ROM |

All are `template: true`, a test never writes the file, read what the machine wrote with `card(2)`. Bundled
modules such as `CE-1600M` go by name. Cards of one project, for example with a write protect switch or a
prepared RAM disk, stay in that project. These cards are a model. A pass proves the software against the
model, not the hardware.

## Limits

- Open bus reads `&FF`, the real machine returns the last byte on the bus.
- `SWRT` keeps a whole field as it is once one of its nibbles is `F`. The Technical Reference keeps each
  `F` nibble on its own. Not measured on the hardware, a test with whole `&FF` fields holds either way.
- The sub-CPU is a model, its firmware is unknown.
- The VS Code debugger needs the GUI app, `build.sh` builds the harness only. Headless there is the harness
  command `trace <file>|off`, from a test `machine.command("trace …")`, the file lands in `$work/out/`, read with
  `src/products/calc-u-1600/tools/read_trace.py`.
- Tests on real cells, battery and power stay on real hardware.

## Notes for tests

- Clock: without `--clock` the harness sets 2000-01-01 00:00:00 when it builds the machine and at the command
  `sync-clock`, then the clock runs in machine time. `restore_state` restores the clock of the saved state too,
  send `sync-clock` after it if a test needs the fixed instant.
