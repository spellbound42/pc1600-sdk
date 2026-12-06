# emu — PC-1600 emulator

Headless PC-1600 for tests and development of any program in this repository. It is the harness program
`calcu` of [Calc-U-1600](https://github.com/tinue/calc-u) by Martin Erzberger (GPL-3.0), with its pytest
driver, in the commit from `VERSION`. Its source stays out of this repository, `build.sh` fetches and builds it.

| File | Content |
|------|---------|
| `VERSION` | calc-u commit in use (tag `calc-u-1600-v0.9.1`) |
| `build.sh` | Fetches the checkout, adds the ROMs, builds `calcu` |
| `cards/` | Neutral memory modules, templates for all projects |
| `requirements.txt` | Python packages for the test suites |
| `src/` | The calc-u checkout and its build, generated, ignored by git |

## Rules

- Do not modify `src/`. Change `VERSION` instead.
- Test a program here before asking for a run on the hardware.
- A pass proves the software against a model. Hardware behaviour stays confirmed on real hardware only.
- Tests and cards of a project stay in that project. Only neutral parts belong here.

## Build

```sh
emu/build.sh
```

Needs git, curl, g++, cmake, ninja, python3 and network (`github.com`, `raw.githubusercontent.com`,
`release-assets.githubusercontent.com`) for the first build, about 90 seconds. Afterwards it runs offline.
To update, change `VERSION` and run it again.

`calcu` starts only with the full ROM set of all models and checks the md5 of each image. `build.sh` gets the
set with upstream `src/products/calc-u-1600/roms/fetch_roms.sh`. Provenance and licensing of the images are
in `roms/README.md` there.

Self test of the driver:

```sh
cd emu/src && python3 -m pytest -n auto products/calc-u-1600/tools/machine
```

## A test project

The guide is `src/products/calc-u-1600/docs/testing/README.md`: setup, fixture `make_machine`, steps, reads,
paths. In this repository a test project needs two files, with paths relative to its own folder:

`pytest.ini`

```ini
[pytest]
pythonpath = ../../emu/src/products/calc-u-1600/tools/machine
             ../../emu/src/library/harness/python
addopts = -p no:cacheprovider
calcu_paths =
    cards = ../../emu/cards
```

`conftest.py`

```python
pytest_plugins = ["calcu_pytest"]
```

```python
def test_answer(make_machine):
    machine = make_machine(slot_2="$cards/ram-1m.module.yaml").type('PRINT "=";6*7')
    assert "= 42" in machine.lcd
```

A report of each run comes from the driver: name a folder with `calcu_report = reports` (and
`calcu_report_title = …`) in `pytest.ini`, add own lines with the hook `pytest_calcu_report_facts(config)`
in `conftest.py`, see section "The run's report" of the guide.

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
