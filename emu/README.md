# emu — emulator for the test suites

The test suites run on two parts of other projects by Martin Erzberger, neither is part of this repository:

- `calcu`, the headless PC-1600 of [Calc-U-1600](https://github.com/tinue/calc-u) (GPL-3.0). `build.sh`
  fetches and builds it.
- `calcu-testkit`, the pytest driver of [Calc-U-SDK](https://github.com/tinue/Calc-U-SDK), contributed by the
  author of this repository. Its manual is `docs/testkit/manual.md` there.

| File | Content |
|------|---------|
| `VERSION` | Calc-U-1600 release tag in use |
| `build.sh` | Fetches the checkout, adds the ROMs, builds `calcu` |
| `requirements.txt` | Python packages for the test suites, with the driver |
| `cards/` | Neutral memory modules, templates for all projects |
| `src/` | The checkout and its build, generated, ignored by git |

## Setup

```sh
python3 -m pip install -r emu/requirements.txt
emu/build.sh
export CALCU="$PWD/emu/src/build/tools/library/harness/cli/calcu"
```

The dev container installs the packages and sets `CALCU`, there only `emu/build.sh` is left. `build.sh` needs
git, curl, g++, cmake, ninja and network for the first build.

To update, change `VERSION` and run `build.sh` again. The driver works with every emulator that speaks its harness
protocol and says which side to update if not. After a change of `requirements.txt` rebuild the container.

## Rules

- Do not modify `src/`.
- Tests and cards of a project stay in that project. Only neutral parts belong here.
- A pass proves the software against a model. Hardware behaviour is confirmed on hardware only.

## Cards

| Card | Module |
|------|--------|
| `ram-256k`, `ram-512k`, `ram-1m` | Vertically banked RAM for S2, blank, mirrors lower banks above its capacity |
| `rom-32k` | 32 KB ROM for S1 or S2, every byte `&55`: differs from an empty slot, `MEMORYCHK` reports ROM |
