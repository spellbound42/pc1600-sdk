# SHARP PC-1600 System Documentation

Consolidated reference for assembler programming on the PC-1600, built from the two main
manuals. It describes the stable programming interface of the system. ROM internals are not
part of it.

It is an independent summary in own words. The sources are cited, no text or figures are
reproduced.

## Index

| File | Content | Main sources | Status |
|------|---------|--------------|--------|
| `memory.md` | Memory map, banks, slots, module header, vertical bank switch | TR 2.1, 3.12–3.13, 7.2; SH B1 | draft |
| `ports.md` | I/O ports with bits and function | TR 7; SH E6 | draft |
| `system-ram.md` | Work area, sorted by address | TR 6; SH E7 | draft |
| `entry-points.md` | All entry points, with links to their detailed descriptions | TR 3; SH E8 | draft |
| `iocs-display.md` | LCD, character set | TR 3.1; SH B5 | draft |
| `iocs-keyboard.md` | Keyboard, key codes | TR 3.2; SH B6 | draft |
| `iocs-files.md` | File API, FCB, RAM disk format and functions | TR 3.3, 5.5–5.6; SH B14 | draft |
| `iocs-disk.md` | Floppy disk | TR 3.8; SH B13 | draft |
| `iocs-serial.md` | RS-232C and SIO | TR 3.6; SH B9 | draft |
| `iocs-printer.md` | Printer, plotter | TR 3.7; SH B10–11 | draft |
| `iocs-cassette.md` | Cassette tape | TR 3.11; SH B12 | draft |
| `iocs-timer-sound.md` | Timer, analog port, beep | TR 3.9–3.10; SH B7–8 | draft |
| `system-startup.md` | Reset, boot, interrupts, processors, sub-CPU | TR 3.4–3.5; SH B2–4; SM 2 | draft |
| `basic.md` | Interpreter API, data formats, token codes | TR 4; SH C, E5 | draft |

Status values: `planned`, `draft`, `reviewed`. `reviewed` means checked in a second pass against
the page images. No file is reviewed yet, only the values named in the files were checked.

Open questions and unsettled disagreements are marked at their place, see [Markers](#markers). The
list of all of them: `grep -n "\[CONFLICT\]\|\[OPEN\]" docs/curated/*.md`.

## Sources

| Tag | Document |
|-----|----------|
| `TR` | PC-1600 Technical Reference Manual (SHARP) |
| `SM` | PC-1600 Service Manual (SHARP) |
| `SH` | PC-1600 Systemhandbuch (David von Oheimb, 1987) |
| `MS` | PC-1600 MemSlot Signals (community) |
| `RA` | PC-1600 RAM-Allokation (community) |

Citations give the section and the printed page, e.g. `TR 3.3.2 p.48`, `SH B14 p.47`.
`MS` and `RA` are cited by page, e.g. `MS p.2`.

## ROM version

`[ROM]` findings and the ROM addresses in these files refer to the newer ROM version of the
PC-1600 and its peripherals, known as the "new" ROM. The TR guarantees that the IOCS entry
addresses do not change between versions (TR 3 p.12), internal addresses may differ.

## Scope

Included:

- Stable entry points: jump table addresses and everything documented in the TR
- System RAM addresses and I/O ports
- Data structures and formats that belong to these interfaces

Excluded:

- Internal subroutines and their addresses, which vary between ROM versions.
- Handler addresses in token tables, for the same reason. `basic.md` lists token codes only.
- Programming examples (SH D) and general Z80 or BASIC basics
- Schematics and hardware details that are not needed for programming

## Conventions
 
- **Language:** English.
- **Numbers:** SHARP notation. Hexadecimal with `&` prefix (`&01E7`, `&83`). Decimal
  numbers have no prefix.
- **Banked addresses:** SHARP notation `#bank,address`, e.g. `#3,&4008`. The two ROM
  variants of bank 3 are written `#3a,&4008` and `#3b,&4008` (documentation only).
- **Code spans:** Addresses and values are always set in backticks.
- **16-bit values:** Little endian unless stated otherwise.
- **Registers:** `A`, `HL`, `(HL)` = content at address `HL`. Alternate registers are
  written `A'`, `HL'`.
- **Pages:** Printed pages. TR printed page = PDF page − 8, checked on sections 3.3.3, 3.12, 3.13
  and 7.2. SH printed page = PDF page.
- **Names:** Names follow the TR, otherwise the SH. Routines that the TR marks only by entry address
  keep the TR name, where only the SH has a name it is used. Differing SH spellings are taken as
  typing noise.
- **Readings:** Where a source is misprinted or unclear, the file says how it was read, at the
  value concerned.

## Markers

| Marker | Meaning |
|--------|---------|
| *(none)* | Documented in the TR. The TR takes precedence over the SH. |
| `[SH]` | Documented in the SH only, not guaranteed by SHARP |
| `[MS]`, `[RA]` | Documented in that community source only, not guaranteed by SHARP |
| `[ROM]` | Confirmed from the ROM of this version, with ROM address |
| `[OBS]` | Observed in a test run, not confirmed from a document or the listing. Says where it ran: emulator with the original ROM, hardware, or both |
| `[CONFLICT]` | Sources disagree and it is not settled. Both statements are given with citations. Where the file uses one of them, it says which and why |
| `[RESOLVED]` | Sources disagree, the ROM of this version settles it. Both statements with citations, the result as `[ROM]` with address |
| `[DECIDED]` | Sources disagree, neither the ROM nor a test settles it. Both statements with citations, the choice of this document with its reason |
| `[OPEN]` | A question that the sources do not answer, or a result not checked on hardware |
| `[OCR?]` | Source text is unclear and could not be confirmed from the page image |

The TR is the source for the interface, the ROM for the actual behaviour of this ROM version.
A difference between the two is marked `[RESOLVED]`.

OCR text from the SH is checked against the page image wherever a value is in doubt.

## Maintenance

- A finding that is not settled is marked `[OPEN]` at its place, a disagreement of sources
  `[CONFLICT]`. A guess is marked as a guess and not written as a fact.
- When the ROM settles a `[CONFLICT]`, it becomes `[RESOLVED]` with the `[ROM]` result. A statement of
  a source is never replaced, it stays with its citation.
- A `[CONFLICT]` that neither the ROM nor a test can settle may become `[DECIDED]` when a choice can be
  justified. The reason is given with it.
- A result from a test run is marked `[OBS]` with where it ran.
- The documents give ROM addresses and source citations, no paths outside `docs/curated/`.

The documents name no project of this repository, neither by name nor by path.
