# fbrowse — Implementation

How the code is organized, built and tested. What the program does is in `requirements.md`, how it
works in `architecture.md`.

## Directory structure

```
projects/fbrowse/
  README.md  requirements.md  architecture.md  implementation.md
  Makefile            both variants
  main.c              start, main loop, end with the load command, FBD: ENTER, `+ - /` on directories, F6 filter
  pane.c/.h           pane model: device, list, cursor, marks, FBD: S3 directories (MEP)
  view.c/.h           output: split view, zoom view, menu line, dialogs
  menu.c/.h           function key tables per state
  ops.c/.h            copy, delete, rename, load, dialogs
  FB.BIN  FBD.BIN
  docs/               manuals EN/DE (Markdown, PDF), images/ (screenshots)
  test/               the suite, see "Tests"
```

## Project specific code

- The MEP calls `CDIR`, `DIRMODE` and `FILEMODE` (E1) belong to an extension module, not to the
  PC-1600 ROM. They stay in the project, the ROM layer of the SDK covers the SHARP ROM only.

## Build

- `Makefile` on `../../sdk/mk/pc1600.mk`. `make` builds both variants, `make VARIANT=FBD`
  one of them, both with `AUTOSTART`. FB: objects in `build/`, `CODE_LOC = 0xC0C5`, restart with
  `CALL &C0C5`. FBD: objects in `build/fbd/`, `-DFEATURE_DIRS -DFEATURE_SORT -DFEATURE_FILTER`, `CODE_LOC = 0x80C5`,
  `DATA_LOC = 0xC0C5`, restart with `CALL &80C5`.
- Variants differ by feature switches `FEATURE_<name>`, set by the Makefile as `-D` in `CFLAGS`,
  never by the name of a variant. `#ifdef FEATURE_DIRS` marks the code of E1. `paneDirs()` is 0
  in FB, so the checks for subdirectories (`cursor <= paneDirs`) cost FB nothing. FB keeps its
  size: a second function for the directory pass made `paneRead` 126 bytes larger, so both passes
  share one loop. `#ifdef FEATURE_SORT` marks the code of E4: `qsort` of the SDCC library at the
  end of `paneRead`, once for the subdirectories, once for the files (about 420 bytes in FBD). `paneSizes` finds the files with `bsearch` in the sorted list
  instead of a pass over the list per directory entry. `#ifdef FEATURE_FILTER` marks the code
  of E3, it needs `FEATURE_DIRS`: F6 is `FLT` there, going up is `-`.
- `DATA_LOC` behind all code areas. The linker places `_HOME`, `_GSINIT` and `_GSFINAL` behind
  `_CODE`, so the code ends at the end of the last of them, not at the end of `_CODE`. `crt0`
  clears `_DATA` at the start, so an overlap destroys code.
- The entries of the panes follow the data (`sdkReadAvailableRAM`, up to below `PTRG`, the lowest
  work area of the peripherals). `paneInit` gives each pane as many as fit, at most `PANE_MAX_ENTRIES`: 64, FBD 128 (`-DPANE_MAX_ENTRIES=128` in the Makefile, at most 255 as the counts are `UCHAR`). The header line has three digits for the count. A CE-1600F starts its area at `&EBD7`, without it `PTRG` is `&EFFF`.
- `test/conftest.py` checks the map of each variant before each run: the code ends below
  `DATA_LOC` (FBD: also below `&C000`, in S0), and 32 entries per pane (FBD: 128) fit behind the
  data below `&EBD7` (L1). It stops with a message.
- Room for code and entries is limited: `--opt-code-size` of SDCC gains next to nothing. What
  helped:
  - The SDK formats 32 bit numbers and computes the free bytes without the 32 bit division and
    multiplication of SDCC (about 470 bytes).
  - Entries go through `paneEntry`, a function, which is smaller than indexing at each place.
  - No `%` or `/` on `UCHAR` with a constant that is not folded: the promotion to `int` links the
    signed division of the library (about 130 bytes). DEV wraps with a mask.
  - One number format (`sdkUlongToDecGrouped`) for sizes and counts, so `sdkUshortToDec` is not
    linked.
  - The directory entry of `exists` and `copyFile` lives in the record buffer of `pane.c`.
  - SDCC 4.2.0: `line.text + LCD_COLUMNS - filterLen` (pointer + constant - `UCHAR`) loses the
    high byte of the address. A `UCHAR` variable for the offset avoids it, see `view.c`.
  - Rewrites of a function may make it larger (a ternary in `opsLoad`: +166 bytes). Measure in
    `build/*.lst`.

## Tests

The suite is part of the sample: lean and readable without tool support.

- Integration tests in the emulator, on the driver `calcu-testkit`. No component tests.
- Each test is a short operating story: prepare the devices, start FB, press keys, check the
  result. 5 to 15 lines, readable without comments.
- Checks on two levels:
  - Display: whole LCD lines as text. Inversion and cursor only where they are the point of the
    test, through a small helper on the LCD dots.
  - Effect: files on S3 checked directly in the host folder (present, content byte exact). S2
    through FB itself or by copying back to S3.
- Scope: the normal case of each function and the important special cases (empty device, no
  module, no S3, target exists, invalid name, cancel, truncated list). Device errors such as
  "full" only where they are easy to set up.
- The suite runs in under 30 s with `-n auto`.
- Devices: `S2:` with a RAM module card, formatted per test. `S3:` through the host drive, a copy of
  `test/s3/` in `tmp_path` per test. `X:` through the CE-1600F on the CE-1600P with a copy of a
  formatted floppy.
- Each test runs for both variants (fixture `variant`, ids `[FB]` and `[FBD]`). FBD gets a CE-161
  in S1 as extension memory. `@pytest.mark.only("FBD")` keeps a test to one variant.
- The suite does not build. `conftest.py` stops with a hint if a binary is older than a source
  file. Run: `make`, then `python3 -m pytest -n auto` in `test/`.
- No report.

```
test/
  pytest.ini  conftest.py     fixtures and helpers
  s3/                         template files for S3
  test_start.py               start layouts
  test_navigation.py          scrolling, header and menu line (UP/DN, RCL), pane switch, DEV, BREAK
  test_marks.py               SPACE, ALL
  test_zoom.py                zoom view (MODE)
  test_delete_rename.py       DEL, REN
  test_copy.py                CPY
  test_dirs.py                S3 directories (FBD)
  test_filter.py              filter (FBD)
  test_sort.py                sorted lists (FBD)
  test_refresh.py             refresh with *
  test_load.py                load
  make_screenshots.py         screenshots for the manuals, not part of the suite
```
