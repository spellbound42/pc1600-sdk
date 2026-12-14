# PC-1600 SDK

C development kit for the SHARP PC-1600 with SDCC 4.2.0 for Z80.

## Content

| Path | Content |
|------|---------|
| `include/PC1600.h` | Includes the complete API |
| `include/types.h` | Types, constants and macros, used by both layers |
| `include/rom/` | ROM layer: `entry`, `sysram`, `ports`, `keys`, `memmap`, one header per module |
| `include/util/` | Util layer: one header per module |
| `src/rom/` | ROM layer: `display`, `graphics`, `keyboard`, `memory`, `file`, `ramdisk`, `timer`, `beep`, `serial`, `bankcall`, `power` |
| `src/util/` | Util layer: `console`, `input`, `system`, `memory`, `file`, `format`, `lcd`, `timer` |
| `crt/crt0.s` | Startup code, not part of the library |
| `tools/makePC1600.c` | Host tool, turns `.ihx` into a PC-1600 `.BIN` |
| `mk/pc1600.mk` | Build rules for projects |

`make` builds `build/libpc1600.lib`, `build/crt0.rel` and `build/makePC1600`. Both layers go into this
one archive, one object per function, so a program links only the functions it uses. See
[Link granularity](#link-granularity).

## Layers

| Layer | Content | Names |
|-------|---------|-------|
| ROM | One wrapper per ROM routine, embedded assembler, no logic of its own | As in the ROM: `KEYDIRECT` |
| Util | C on top of the ROM layer, assembler only with a reason | `sdk` plus CamelCase: `sdkWaitKeyPress` |

Layers follow the topic and the dependencies, never the language of the code. Further layers by topic,
e.g. graphics, come when a program needs them.

Rules for both layers:

- Code specific to one project stays in that project. It moves here when it is clearly general. A
  second project that needs it is a good sign, not a condition.
- The SDK depends on no project, not even in a comment or a document: no project names, paths or
  references to a project's design. Projects depend on the SDK, never the other way round. Reasons from
  a project go into the SDK in its own words.

### ROM layer

- ROM routines are not renamed and not reinvented. A ROM routine is called by its wrapper.
- The ROM layer covers official API only: TR and `[SH]` entries of the jump table, ports and system RAM
  addresses.
- An entry of the jump table gets a wrapper if it can be called on its own, its input and output are
  documented in `docs/curated/`, and it needs no state of the BASIC interpreter. TR or `[SH]` makes no
  difference. Entries whose registers are unclear get no wrapper. Out of scope: `RST` and interrupt
  entries, parts of the power-off, the PC-1500 emulation, Japan mode, unused entries.
- A gap or an unclear point in `docs/curated/` is first checked in the TR, then in the SH. If that
  clears it, `docs/curated/` is updated with the source, then the wrapper is written. Otherwise the
  entry stays out.
- BASIC entries are out of scope for now: arithmetic and conversion on the BASIC register `XX` (`&FA00`)
  and the interpreter itself.
- Ports are covered completely, as `PORT_` plus the register name of the TR or the SH: `PORT_MAP`,
  `PORT_OPB`. A port without such a name is named after device and function: `PORT_LCD1_CMD`. Where
  read and write have different names or functions, both get a name.
- System RAM addresses are covered where `docs/curated/system-ram.md` names them, in a name column or
  as a name in the description (`S0MTb` becomes `S0MTB`). Plotter, cassette and BASIC addresses are
  out of scope for now. An unnamed address gets an SDK name only when a wrapper or a project needs it,
  marked "SDK name" with its source.
- Bits and values in the parameters and results of a wrapper get constants in its header, named after
  the TR or the SH where they have a name, otherwise SDK names, with the source. Bits of ports and system
  RAM get constants only when code needs them, as unnamed addresses do. Bits on which the sources
  conflict get none.
- A constant names its wrapper by its prefix: the wrapper name or the common stem of a wrapper group
  (`KEYSTAT_` for `KEYSTATSET` and `KEYSTATREAD`), otherwise a topic of the module (`COMSIG_`,
  `FILE_ERR_`). Structures and ports take their TR name (`FCB_`, `MAP_`).
- References go both ways: the comment of a constant block names every wrapper that uses it, and each
  of these wrappers names the prefix in its comment, or in a comment that covers its group.
- Where the TR or the SH has a name, the SDK uses it, also in place of an earlier SDK name. Spaces in
  a name become `_`.
- An entry, port or address on which the sources conflict is left out until the conflict is resolved.
- Parameters of a wrapper follow the ROM registers where `sdcccall(1)` allows it.
- When `sdcccall(1)` cannot pass all parameters in the registers the ROM expects, the wrapper is a plain
  C function, not `__naked`. It writes the parameters to the system RAM addresses the ROM reads, as
  `LINE` does, or to static variables of the module, from which its assembler loads the registers.
  The assembler block relies on no register contents set by C code. Such wrappers are not reentrant, so
  an interrupt handler must not call them.
- A ROM routine reached through an IOCS dispatcher with its number in `C` (`FILE` `&01DE`, `COM` `&01D8`,
  `TIMER` `&01D5`) gets a wrapper of its own, named after the routine in the TR or the SH, spaces replaced
  by `_`: `OPEN_FILE`, `CSNDA`. The dispatcher gets no public wrapper, a function number is no parameter.
- A wrapper adapts the ROM interface to C and nothing more: it moves parameters into the registers the
  ROM expects, and it turns flags and status bits into C values, for example carry into a `BOOL`
  (`TRUE`/`FALSE`) or an error carry into a defined value such as `KEY_NONE`. It holds no loops, no
  further ROM calls and no decisions of its own.
- A `BOOL` from a flag: if the flag means an error or failure, `TRUE` means success (`BANKSET`,
  `CRSRSET`). If it means a condition or an event, `TRUE` means the condition (`BREAKCHK`, `SWAIT`
  stopped by BREAK, `PRTANK` at the right most column).
- ROM wrappers use the types of `types.h` in the header and in the definition: `CHAR` for characters,
  `UCHAR` or `BYTE` for bytes.

### Util layer

Scope:

- The util layer builds on the ROM layer and on other util functions. It holds nothing the ROM already
  does.
- Exception: a util function may replace a ROM routine where a measurement on the hardware shows a gain
  in speed that programs need, such as full screen updates in games. It keeps the interface of the ROM
  routine as far as C allows, and its header comment names the routine and the measurement
  (`sdkLoadLcdLine`: `LOADLCD`).
- C first. Assembler where C cannot do it (linker symbols, register interfaces, `__naked`) or where a
  measurement shows the gain in size or speed. The comment of the function gives the reason
  (`// Assembler: …`).
- No two util functions do the same.
- No `printf`, `sprintf` or `puts`: `printf_large` of SDCC alone costs 2818 bytes. Numbers are
  formatted by the `sdk…To…` functions. From the C library only small functions that link one by one,
  such as `memcpy`, `memset` and `strchr` of `<string.h>`.
- `strchr` is a builtin of SDCC 4.2.0 and is inlined. Two `strchr` in one condition can start the second
  search where the first one ended. `strpbrk` is a plain library function and finds any of several
  characters in one call. `qsort` and `bsearch` of `<stdlib.h>` are there as well.

Design:

- Orthogonal: a function does one thing, combining them is left to the caller. A convenience function
  is a thin composition of others (`sdkPrintLine`: erase the line, set the cursor, print) and is added
  for a common pattern. Several callers are a good sign, not a condition.
- A mode parameter or a function per case: a parameter that selects code paths links all of them. Cases
  with a different meaning or a heavy dependency get a function each (`sdkUshortToDec`,
  `sdkUlongToDec`, so only the second links the 32-bit division). A parameter fits where the cases share
  nearly all code and the branch is small (`aWidth`).
- Symmetry where it costs nothing: an unused function costs no memory, so obvious counterparts are
  offered complete (`Set` and `Read`, `Byte` and `Word`, `Ushort` and `Ulong`). Nothing speculative
  beyond that.
- Mechanism, not policy: no messages, no texts, no decisions of the user interface. The caller decides,
  as for BREAK in `sdkAskYesNo`. The module `console` is output by its purpose.
- One error model: a `BOOL` for success or failure is `TRUE` on success (`sdkPathToFcb`), a query
  returns `TRUE` for its condition (`sdkIsDirectMode`). Error codes of the ROM such as
  `FILE_ERR_` are passed on unchanged. Own codes are named constants (`ANSWER_`). No global error state.
- Memory belongs to the caller: no heap and no static buffer as a result. A function that writes into a
  buffer of the caller names its size as a constant in its header, `&00` included (`FILENAME83_SIZE`,
  `HEX_BYTE_SIZE`). Without another result it returns the buffer (`sdkByteToHex`), with one it returns
  that (`sdkPathToFcb`).
- The machine is left as found: a function that changes a bank, a port, the vBank or the interrupt
  state restores it (`sdkDetectVBanks` with `__critical`). An exception is stated in its comment. A
  function whose purpose is the change names in its header what it changes (`sdkSelectBank`,
  `sdkWaitKeyRelease`).
- State only where it cannot be avoided, named in the comment (`clipPos` of `putchar`). Such a function
  is not reentrant. An interrupt handler calls a util function only where its comment allows it.
- Parameters: a buffer that is filled comes first, then the source, then options
  (`sdkUshortToDec(aBuf, aValue, aWidth)`). An output parameter for a result comes last, as in the ROM
  wrappers (`sdkReadAvailableBytes(aFCB, aBytes)`, `GET_ALLOC`).
- Dependencies: a function that links something heavy, such as 32-bit arithmetic or a function of the C
  library, says so in its header comment.
- Every util function has tests in the SDK suite.

Names:

- Util functions carry the prefix `sdk`. Only `putchar` keeps its name, as `<stdio.h>` requires it.
  Macros, constants and types need no prefix.
- Util names use `Get` and `Read` as the ROM mostly does: `Get` takes the next item from a buffer or
  stream and consumes it (`KEYGET`), `Read` returns a state, memory or a dot and changes nothing, its
  counterpart is `Set` (`KEYSTATREAD`, `KEYSTATSET`). ROM wrappers keep their ROM names, even where
  these differ (`GET_ALLOC`, `SEQUENTIAL_RD`). `Read` marks a query of a state
  (`sdkReadAvailableBytes`). A result computed from the arguments alone gets no `Read`.
- A query with a `BOOL` result is named `Is<Condition>` (`sdkIsDirectMode`, `sdkIsWritableRAM`).
- Output follows the ROM as well: `Print` for text on the LCD (`PRT`: `PRTANK`, `PRTASTR`), `Out` for a
  device (`OUT`: `SOUT`, `BOUT`).
- Util names spell their words out (`sdkNewLine`). Units and established terms keep their short form
  (`KB`, `RAM`, `FCB`, `vBank`, `83` for the 8.3 file name). A conversion is named `<Source>To<Target>`
  (`sdkPathToFcb`, `sdkFcbNameTo83`). Its type word names the role: `Byte` and `Word` for a bit pattern shown in hex
  (`sdkByteToHex`), `Ushort` and `Ulong` for a value shown in decimal (`sdkUlongToDec`).

Types:

- Util functions use the types of `types.h` by role: `CHAR` for text, `BYTE` for raw data and bit
  patterns, `USHORT8`, `USHORT16` and `ULONG32` for numbers such as counts, indices, slots, lines and
  widths, `UCHAR` for codes such as key codes, `ANSWER_` and `FILE_ERR_` results, `BOOL` for `TRUE` and
  `FALSE`.

Structure:

- Modules group functions by topic. Their size does not matter, the linker takes single functions, see
  [Link granularity](#link-granularity). A module without a topic of its own is split.
- A util module may share its name with the ROM module it builds on (`util/file` on `rom/file`). Util
  headers therefore use the guard `__pc1600_util_<module>_included`, and objects are built per layer
  as `build/<layer>/<module>/<name>.rel`.

## Link granularity

Modules group the code by topic. Each function of a module sits in `#ifdef L_<name>` ... `#endif`, with
its comment. The build compiles the module once per guard into `build/<layer>/<module>/<name>.rel`, so
`libpc1600.lib` holds one object per function. The linker takes only the objects a program references,
directly or through other functions. SDCC 4.2.0 has no `--gc-sections`, objects are the only granularity
the linker knows.

Rules:

- Every function gets a guard named after it: `L_OPEN_FILE`, `L_sdkPathToFcb`. The guard starts in
  column 0, the build reads the names from there.
- Static helpers, data and state used by one function only go into the guard of that function and stay
  `static`: `copyField` in `L_sdkPathToFcb`, `clipPos` in `L_putchar`.
- What several functions share becomes an internal object with a guard of its own. Its symbols carry the
  prefix `pc1600_` and are declared at the top of the module, not in a header: `pc1600_fileCall`,
  `pc1600_comEnable` with its variables.
- Nothing but `#include`, `#define`, declarations and comments outside the guards. The build checks this:
  the module compiled without a guard must be empty, and each object must define the symbol its guard
  names.

## Key input

| | `KEYGET` | `sdkWaitKeyPress`, `sdkAskYesNo` | `KEYDIRECT`, `sdkGetKeyDown`, `sdkWaitKeyDown` |
|---|---|---|---|
| Question | What was typed? | Which key is pressed now? | Which key is held, which went down? |
| Source | Key buffer | Key scan, clears the key buffer | Key scan, clears the key buffer |
| Type ahead | Kept | Lost | Lost |
| Key down before the call | – | Does not count | Counts once all keys were up before (`sdkGetKeyDown`, `sdkWaitKeyDown`) |
| SHIFT, SML, KBII | Converted | Not converted | Not converted |
| Waiting | About 10 minutes, then timeout and auto power-off | No limit | None, or up to 255 ticks (`sdkWaitKeyDown`) |
| Use for | Text, menus | Confirmations | Games: `KEYDIRECT` for held keys, the others for keys that go down |

Rules:

- Use one of them per dialog: `KEYDIRECT` clears what `KEYGET` would read.
- Confirmations run on `KEYDIRECT`, so a key typed ahead cannot answer them.
- `sdkAskYesNo` returns `ANSWER_YES`, `ANSWER_NO` or `ANSWER_BREAK`. The caller decides what BREAK means.
- `sdkWaitKeyRelease` clears the BREAK latch, so a BREAK pressed before a question cannot answer it.
- `sdkWaitKeyPress` and `sdkAskYesNo` act on key down, so the program reacts at once. They wait for the
  release first, so a key held from before, such as the answer to the last question, cannot answer.
- The util functions on `KEYDIRECT` share one state, whether all keys were up since the last key
  they returned. They can be mixed: a key counts once, whichever of them returned it.
- `sdkWaitKeyDown` counts its time in `sdkTicks`, so `sdkStartTicks` must run first.
- Call `sdkWaitKeyRelease` where control leaves these functions: before the program returns to BASIC
  and before `KEYGET`. A key or a BREAK latch left over would reach them.
- Typed input calls `KEYGET` directly, there is no util wrapper for it.

## Use in a project

```make
TARGET    = MYPROG
OBJECTS   = build/main.rel
HEADERS   = myprog.h
CODE_LOC  = 0xD000
DATA_LOC  = 0xE800

include ../../sdk/mk/pc1600.mk
```

Adjust the relative path of the include. `make` builds the SDK as well. `crt0.rel` is linked first and
starts at `CODE_LOC`, which is the load address of the program. Start with `CALL &D000` for this example.
`DATA_LOC` must lie above the code. `crt0` clears `_DATA` (globals without initializer start with 0, as
in C), then copies the initializers.

Optional before the include: `BUILD` (folder of the objects, default `build`), `CFLAGS` (further
compiler options) and `AUTOSTART` (any value: the header gets `CODE_LOC` as auto-start address, so
`BLOAD` starts the program and `CALL` is needed only for a restart). Variants of a program from one source each take their own `BUILD`, their
`CFLAGS` (e.g. `-DNAME`) and their `CODE_LOC` and `DATA_LOC`.

## Tests

After changes run the SDK test suite (`test/`, see its `README.md`; it builds stale stubs itself and
writes a report to `test/reports/`), then the suites of the programs that use the SDK. They include
`mk/pc1600.mk` in their Makefile.

Not exercised on hardware so far: `LINE`, `KEYGETR`, `sdkIsWritableRAM` with slot 1.
