# PC-1600 SDK test suite

Regression safety net for `libpc1600.lib`, run on the emulator (`emu/`, driver `calcu-testkit`).

```
make -C sdk/test                       # build all stubs (optional, see below)
python3 -m pytest sdk/test -n auto     # run
```

Before the tests start, the suite builds every stub of the run that is older than one of its sources
(SDK sources, `mk/`, `agent/`, `stub.c` and its local includes, see `stubs.py`); make rebuilds the lib
too if needed. A failed build stops the run. Each run writes a report to `test/reports/` (`latest.md`,
the last 20 runs, not in git), the driver's report (`calcu_report` in `pytest.ini`). Its header names `libpc1600.lib` with its hash and
the stubs of the run: `up to date` or the rebuilt ones.

## Principles

1. **Emulator only, asserts in pytest only.** The tests drive a test agent on the target: a test BIN
   (stub) holds no test logic, only thunks, the call block and the agent loop.
2. **Scope:** every public function has at least one happy path test plus its essential special and
   error cases (an error result of the SUT is an expected, green result). No coverage target.
3. **ROM layer:** tests check the wrapper contract, not the ROM: parameters arrive, the result and
   flags map to the documented return value (BOOL rule of the SDK README), documented state is kept.
   The ROM behaviour itself is the emulator's business.
4. **Util, game and engine2d layer:** tests check the behaviour, including limits and invalid input. These layers grow,
   their tests grow with them.
5. **One stub per SDK module**, linked against `libpc1600.lib` like a real program: `crt0` first,
   loaded at `&D000`, started with `CALL` from BASIC.
6. **One snapshot per stub:** one machine per test file boots the stub, runs it to `agentReady` and
   saves the state once. Every test starts with `restore_state`, so tests are independent and cheap.
7. **Sensitivity check:** when a test is written, it is run once with a deliberately wrong expected
   value and must fail. No deliberately failing tests stay in the suite.

## Test agent and call block

The pattern is a test agent on the target, driven by remote calls through the debugger. The agent
loops (`agent/agent.c`): it reaches `agentReady`, where pytest has a break point; if `cmd` is
`AGENT_CALL`, it calls the thunk at `fn`, sets `cmd` to idle and increments `count`. pytest
(`sdkcall.py`) pokes `fn`, the arguments and `cmd`, lets the agent run to `agentReady` again, checks
`cmd` and `count` and peeks the result.

| Field | Bytes | Content |
|---|---|---|
| `cmd` | 1 | `AGENT_IDLE` 0, `AGENT_CALL` 1, `AGENT_EXIT` &FF (return to BASIC) |
| `count` | 1 | incremented after each call, for checks |
| `fn` | 2 | address of the thunk to call |
| `args` | 16 | packed arguments, little endian |
| `ret` | 4 | return value: BOOL, BYTE, WORD, ULONG or pointer |
| `buf` | 256 | buffer for pointer arguments and results |

The call block is the global `cb`. pytest takes the addresses of `cb`, `agentReady` and the thunks from
the linker map, none of them is fixed. The layout is defined in `agent/agent.h` and mirrored in
`sdkcall.py`.

**Thunks:** one per tested function, named `call_<function>`, not static. A thunk takes its arguments
from `cb` and writes the result there with the macros of `agent.h`:

```c
void call_sdkUlongToDec(void) { RET_PTR(sdkUlongToDec((CHAR *)BUF, ARG_ULONG(0), ARG_BYTE(4))); }
```

The test calls it by the function name and packs the arguments with a `struct` format:

```python
agent.call("sdkUlongToDec", "IB", 1234567, 8)
assert agent.cstr() == " 1234567"
assert agent.ret_word == agent.buf_address
```

Pointer arguments point into `buf`; the stub states its buffer use in a comment (e.g. result at 0,
input at 128). A returned pointer is checked against `agent.buf_address`. To see how far a function
writes, the test fills `buf` before the call and checks the bytes after the terminator.

## Layout

```
test/
  README.md
  Makefile                   builds all stubs
  pytest.ini, conftest.py    fixtures: one machine per test file, restore per test
  sdkcall.py                 Agent: start, call, buf access, results, address(symbol)
  ports.py                   simulated input ports the emulator does not have
  files.py                   helpers for stubs with the file thunks (FCB, records, search)
  agent/agent.h, agent.c     call block, agent loop, agentReady
  agent/stub.mk              build rules for the stubs (STUB.BIN, &D000, data at &E800)
  rom/<module>/stub.c, Makefile, test_<module>.py
  rom/file/thunks.h          file thunks, also included by rom/ramdisk to look at the disk
  util/<module>/stub.c, Makefile, test_<module>.py, test_util_<module>.py if rom/<module> exists
  game/<module>/stub.c, Makefile, test_<module>.py
  engine2d/<module>/stub.c, Makefile, test_<module>.py
  engine2d/game.h            groups, objects and types of these stubs, a dependency in their Makefiles
  objects.py                 the same objects and types for the tests
  util/memory/vbankcheck.py   checks shared by one test file per RAM card (MACHINE is per file)
```

A new module: create the directory with `stub.c` (thunks, `main` calls `agentRun()`), a `Makefile`
with the single line `include ../../agent/stub.mk` and `test_<module>.py`. `test/Makefile` finds it.

`STUB.BIN` and `build/` are build output and stay out of git (`.gitignore`). `sdkcall.py` refuses a stub
whose code reaches `DATA_LOC`.

## Driver mechanics

- Debug target is `SC7852`, memory space `memory`. The session has methods for `peek`, `poke`,
  `expect_memory`, `registers`, `step`, `resume`, `run_to`, `save_state`, `restore_state`.
- A call while paused at `agentReady` is `poke` (mailbox), `run_to(agentReady)`: `run_to` runs a
  paused machine on past its PC. Where the test waits itself before `run_to` (`start_call`, `run`,
  `idle`, `exit`) it is `step()`, `resume()`: the machine runs only within a wait, and after
  `resume()` alone a breakpoint set on the PC that still stands on `agentReady` stops it at once.
- Keys: `key` and `type` need a running machine, sent while paused at `agentReady` they fail ("not
  taken within an hour"). A key held during a call is `key-down`, `agent.idle(s)` (the key interrupt
  needs machine time), the call, `key-up`. A function that waits for a key is `agent.start_call()`,
  then `key`, then `agent.finish_call()`.
- Serial: the queues of the RS-232C port and its record of sent bytes are not in the machine state.
  A test reads what was sent from a capture file of its own (a new `capture` completes the old
  file) and feeds only what it reads. The last byte sent needs its character time: `agent.idle()`
  first.
- Clock: without `--clock` the harness sets the clock to 2000-01-01 00:00:00 only when it builds the
  machine and at `sync-clock`; then it runs in machine time. The saved state at `agentReady` holds the
  clock a few seconds later, so the fixture `agent` sends `sync-clock` after `restore_state`: each
  test starts at 01/01 00:00:00, a clock set by SWRT stays set across calls. A test that waits for a
  timer lets the agent run: `agent.run()`, `wait`, `agent.stop()`.
- Start: `NEW0`, `load` the BIN, `type CALL &D000` as a raw command (no settle wait, the agent never
  settles), then `run_to(agentReady)`.

## Status

| Module | Tests | Gaps |
|---|---|---|
| rom/keyboard | 93 | the OFF key in the matrix only by its place in the table; `KEYGET` forced return by setting `&F07A` b4 (real `ALARM$` in rom/timer); `KEYAUX` sub-CPU only as the emulator does it (FALSE) |
| rom/serial | 36 | COM2 (SIO): the harness feeds and captures only the RS-232C port; parity and framing errors; BREAK key during send and receive; `CERCV` signals |
| rom/timer | 30 | `SKEYCHK`, `SKEYGET` (no external keyboard in the emulator); `SINIT` 1 and 2; power-on by wakeup or CI; tones of `SBEEP` and the alarms |
| rom/beep | 17 | the tone itself (the emulator generates none): only durations and the bits of port `&18` |
| rom/bankcall | 9 | targets in page 1 (bank 0 and 3 are ROM); a restore of `&F07D` other than `&04`; `BANKCALL2` (no C form) |
| rom/power | 5 | the power-on conditions devices, modules and batteries (`&FA21`–`&FA24`); the effect of `ALLCLOSE` in `POCLOS` |
| rom/file | 13 | |
| rom/ramdisk | 9 | |
| rom/display | 44 | `LWIDTH` tested as the ROM does it (always 26); `BSPCTR` off by port `&50` and the dots |
| rom/graphics | 35 | `LINE` only on 45° and axis-parallel lines, no other slopes |
| rom/memory | 24 | |
| util/format | 25 | |
| util/file | 36 | |
| util/system | 3 | |
| util/console | 18 | `printf` only with `%u` and `%s`; `sdkPrintLine` with the PC-1500 font (header: normal matrix only) |
| util/input | 27 | BREAK together with another key (`KEY_NONE`, as `KEYDIRECT` does it); the auto power-off that does not happen while waiting |
| util/lcd | 82 | the speed (no exact timing); the emulator takes bytes while a driver is busy: only the busy test before each write is checked; the lock against the interrupt only by sampling at 1/64 s |
| util/timer | 16 | the tick rate only to ±2 ticks per second; a program in slot 2 (header condition) |
| util/gamepad | 10 | the ports of the module: the emulator has none, `ports.py` patches the reads |
| util/controls | 84 | as util/gamepad; the time of a poll |
| util/sound | 49 | the pitch only to a few percent, from the audio of the emulator |
| util/random | 11 | how random the numbers are: only the sequence and its period |
| util/memory | 28 | `sdkReadSlotRAMKB` with a program module in RAM (header: the program part counts); `sdkDetectVBanks` on a module that mirrors from a vBank other than 0 or does not store above its capacity (header conditions), on ROM or an empty slot in S2 (header: check with `sdkIsWritableRAM` first) |
| game/sprite | 197 | the speed |
| game/scrollring | 160 | the speed |
| game/tilemap | 27 | the speed |
| game/frame | 17 | the gamepad, tested with util/controls |
| engine2d/engine | 101 | the speed; sound during a run (tested with game/frame); a scrolling background |
| engine2d/breakable | 19 | |
| engine2d/edges | 16 | |
| engine2d/spawning | 16 | the clock beyond 65536 frames |
| engine2d/motion | 25 | |
| engine2d/bouncing | 81 | the speed; more than 7 objects in the group |

A test file can plug modules: `MACHINE = {"slot_2": "CE-1600M"}` is passed to the machine. Neutral
cards of `emu/cards` go by `$emu/<name>.module.yaml`. `prepare(machine)` in a test file runs in BASIC
before the stub is loaded, e.g. `files.format_ram_disk`. Data larger than `buf`, such as an FCB, is a
global array of the stub, found with `agent.address(name)`. The data of a stub must end below `&F000`, where the system
RAM begins. The snapshot covers the module content,
so every test starts with the disk as `prepare` left it.
`PROGRAM = True` starts the stub from line 10 of a BASIC program (`10 CALL &D000`, entered in PRO
mode, then `RUN`) instead of a direct `CALL`.

## Not testable (preliminary)

Grows per module.

- Power off and auto power off
- exact timing (timer, beep duration)
- electrical behaviour of RS-232C, handshake on hardware
- whatever the emulator does not model
- `SWRT` with a single `F` nibble in a field: the emulator keeps the whole field, the Technical Reference
  only that nibble. Not measured on the hardware. The test uses whole `&FF` fields, they hold either way.
