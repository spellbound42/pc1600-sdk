# Memory

Memory map, bank switching, slots and module headers of the PC-1600. Ports are described
here only as far as banking needs them, see `ports.md`. The system RAM addresses are listed
in full in `system-ram.md`.

## Pages and banks

The Z80 (SC-7852) address space is divided into four 16 KB pages. Each page selects one of
up to eight banks independently (TR 2.1 p.6, TR 7.2.1 p.223).

| Page | Addresses | Bank bits in port `&31` |
|------|-----------|-------------------------|
| 0 | `&0000`–`&3FFF` | `b0` (bank 0–1) |
| 1 | `&4000`–`&7FFF` | `b3`–`b1` (bank 0–7) |
| 2 | `&8000`–`&BFFF` | `b6`–`b4` (bank 0–7) |
| 3 | `&C000`–`&FFFF` | `b7` (bank 0–1) |

## Memory map (Z80 view)

From TR 7.2.1 p.224. Empty combinations are not listed.

| Page | Bank | Content |
|------|------|---------|
| 0 | 0 | Internal ROM |
| 0 | 1 | Slot mapping only, see [Slot mapping](#slot-mapping) |
| 1 | 0 | Internal ROM |
| 1 | 1 | Slot mapping only, see [Slot mapping](#slot-mapping) |
| 1 | 3 | Internal ROM, two variants `#3a` and `#3b`, see [Port `&3D`](#port-3d-bank-3a3b-sh) |
| 1 | 4 | CE-1600P ROM (printer) |
| 1 | 5 | CE-1600P ROM (floppy disk, cassette) |
| 2 | 0 | Slot 1, first half (A) |
| 2 | 1 | Slot 1, last half (B) |
| 2 | 2 | Slot 2, first half (C) |
| 2 | 3 | Slot 2, last half (D) |
| 2 | 6 | Internal ROM |
| 3 | 0 | Internal RAM |

Bank 7 is unused but addressable (TR 2.1 p.7).

The TR diagram shows slot 2 (C) at bank 1, page 1. This is the mapped state of `SLOT2MAP`
with `A` = `&02`, not the only possible content.

### ROM layout `[SH]`

SH B1 p.7–8.

| Location | Content |
|----------|---------|
| `#0,&0000`–`&3FFF` | Vectors, reset routine, important subroutines. Reachable from all banks. |
| `#0,&4000`–`&7FFF` | Some BASIC commands, editor |
| `#3a,&4000`–`&7FFF` | Interrupt routine, print and key routines, sub-CPU routines, RAM disk, interfaces |
| `#3b,&4000`–`&7FFF` | BASIC commands only |
| `#4,&4000`–`&7FFF` | Plotter, Centronics interface (if connected) |
| `#5,&4000`–`&5FFF` | Floppy (if plotter or Centronics interface connected) |
| `#5,&6000`–`&7FFF` | Cassette interface (if plotter connected) |
| `#6,&8000`–`&BFFF` | Display routines, timer and serial interface control, character and token tables |

SH lists "Bank 3" without a variant letter, `#3a` is the normal state.

### Internal RAM

Bank 0, `&C000`–`&FFFF`, two 8 KB chips (TR 7.2.2 p.225). Layout from TR 2.1 p.7:

| Address | Content |
|---------|---------|
| `&C000` | Header |
| `&C008` | Reserve program area |
| `&C0C5` | Machine program area (allocatable), BASIC program area, variables area |
| `&F000` | Work area, see `system-ram.md` |

Without modules the user area has 11834 bytes. The TR sets `&F000` in parentheses, the
arithmetic range `&C0C5`–`&EFFF` would be 12091 bytes. `[OBS]` Without modules after `NEW0`: `MEM`
= 11834. `PTR1`–`PTR4` hold `&F000`, `PTR5`–`PTRG` `&EFFF`. The variables start at the page
boundary below, `&F899` and `&F864` give `&EF00`. BASIC start and end are `&C0C5`. So 11834 =
`&EF00` − `&C0C5` − 1, and the 257 bytes are the 256 bytes from `&EF00` to `&EFFF` plus one byte
(emulator, original ROM). `[ROM]` ALL RESET sets all pointers to `&F000` (`#0,&06F3`). `[ROM]`
The reset calls `EXROMWK` with `DE` = 0 for each area whose peripheral is absent (`#3a,&6BF0`,
bits from `&F0AE`). `EXROMWK` adds 1 byte to area 5 (`#0,&1AA2`), so without a CE-1600F area 5
keeps 1 byte, `PTR5`–`PTRG` become `&EFFF`, and the variables start a page lower. `[ROM]` `MEM` has
the entry `&0202` (`FUNC`, SH token table). `FUNC` passes the function to the LH-5803 with
start address `&E02D` (`#3a,&5D1D`), so `MEM` is computed in the PC-1500 ROM. `[OPEN]` Where
`MEM` subtracts the last byte. The PC-1500 ROM is not analysed in this repository. `NEW "S0:",n` (also
`"S1:"`, `"S2:"`) reserves the machine program area. `n` is the desired size plus `&C5`. The
area runs from the memory start plus `&C5` to the memory start plus `n` minus 1
(TR 2.2 p.7).

## Bank switching

### Port `&31`

The port is read/write (TR 7.1.1 p.214). The bank bits select the signals `PT`, `PU` and
`PVOUT` (TR 7.2.1 p.224):

| Bank | `PT` | `PU` | `PVOUT` |
|------|------|------|---------|
| 0 | 0 | 0 | 0 |
| 1 | 0 | 0 | 1 |
| 2 | 0 | 1 | 0 |
| 3 | 0 | 1 | 1 |
| 4 | 1 | 0 | 0 |
| 5 | 1 | 0 | 1 |
| 6 | 1 | 1 | 0 |
| 7 | 1 | 1 | 1 |

Pages 0 and 3 only have `PVOUT`, `PT` and `PU` are don't care.

`[DECIDED]` TR 7.2.1 p.224 prints `PT PU PVOUT` = `1 1 0` for bank 7 of page 2. Page 1
prints `1 1 1` for the same bank. The table uses `1 1 1`: `1 1 0` is bank 6, the internal ROM, so
the TR value is taken as a misprint. The ROM does not use bank 7.

Example: page 2 to bank 2 and page 1 to bank 7 (SH B1 p.6)

```
LD   A,&2E      ; 0010 1110
OUT  (&31),A
```

### IOCS routines

Entry points are in TR 3.12.3 p.130–134.

| Name | Entry | Input | Output | Affected |
|------|-------|-------|--------|----------|
| `MEMORYCHK` | `&018D` | `D` = bank (`&00`–`&07`), `E` = upper 5 address bits (`&40`–`&B8`, others 0) | see below | `AF` |
| `BANKSET` | `&0190` | `B` = page (`&01`–`&03`), `A` = bank (`&00`–`&07`) | `CF` = 1: invalid page, see below | `AF` |
| `BANKREAD` | `&0193` | `B` = page (`&01`–`&03`) | `A` = bank (`&00`–`&07`) | `AF`, `B` |
| `SLOT1MAP` | `&0196` | `A` = mapping | – | `AF` |
| `SLOT2MAP` | `&0199` | `A` = mapping | – | `AF` |
| `BANKJUMP` | `&019C` | `A'` = bank, `HL'` = address | Does not return | `AF'`, `BC'`, `DE'`, `HL'` |
| `BANKCALL` | `&019F` | `A'` = bank, `HL'` = address | – | `AF'`, `BC'`, `DE'`, `HL'` |
| `BANKCALL2` | `&0020` | Inline after `RST &20` | Same as `BANKCALL` | Same as `BANKCALL` |

`MEMORYCHK` result:

| `CF` | `A` | Meaning |
|------|-----|---------|
| 1 | | No memory |
| 0 | `b0` = 1, `b1` = 0 | RAM (`A` = `&01`, SH B1 p.7) |
| 0 | `b0` = 1, `b1` = 1 | ROM (`A` = `&03`, SH B1 p.7) |

`[ROM]` `#0,&091F`: `MEMORYCHK` writes a test pattern into the first 8 bytes of the 2 KB block and
restores them. If the pattern stays, the block is RAM. If the block is unchanged, it counts as ROM
only if its first byte is `&55` (module header, `#0,&0A1E`), otherwise as no memory. So the internal
ROM, e.g. `#6,&8000`, gives "no memory". For an odd bank (last half of a slot) it also compares the
first 8 bytes with those of the even bank: equal bytes count as a mirror of a 16 KB module and give
"no memory" (`#0,&0969`, `#0,&09A5`). `[OBS]` Checked (emulator, original ROM).

`[RESOLVED]` `BANKSET`: TR 3.12.3 p.131 returns `CF` = 1 for an invalid page. `[ROM]` `#0,&08E7` ends with `OR B` and never sets `CF`. The page is not
checked: `B` = 0 selects page 0, 4 and above select page 3. `[OBS]` Checked for pages 1 and 2
(emulator, original ROM).

`[ROM]` `BANKJUMP` (`#0,&088A`) pushes the target and returns to it, it does not return itself (TR
3.12.3 p.134). The banks are not restored: a target that ends with `RET` goes back to the return
address on the stack, the caller of `BANKJUMP`, with the banks it left and `&F07D` = `&04`. Port
`&35` is cleared only during the switch.

`[RESOLVED]` `JPHLA`: the SH jump table (Anhang 8) gives a jump to `HL` in bank `A`. `[ROM]` `&001B`
is `RST &18` with the target `#0,&087E`, so `BANKJP` runs first: it sets pages 0 and 1 to bank 0 and
`&F07D` to `&04`, then `#0,&087E` drops `b7` and `b6` of `A` and switches the page of `HL`. A target
that ends with `RET` returns through `#0,&0AE4`, which restores port `&31` and `&F07D`, to the
caller of `JPHLA`. `[OBS]` Checked for page 2, banks 2 and 3 (emulator, original ROM).

`BANKCALL2` format:

```
RST  &20        ; &E7
DEFB bank       ; 0-7
DEFW address
```

Example: `E7 05 08 40` calls `#5,&4008` (SH B1 p.7).

`RST &18` `[SH]`: inter-bank jump with a two-byte inline address. The address also selects
the bank (SH B1 p.7). The TR declares `RST &18` as reserved by SHARP (TR 5.13 p.186).

| Inline address | Target |
|----------------|--------|
| `&0000`–`&3FFF` | Bank 0 |
| `&4000`–`&7FFF` | Bank 3 |
| `&8000`–`&BFFF` | Bank 6 |
| `&C000`–`&FFFF` | Bank 0, `&4000`–`&7FFF` |

`[ROM]` `BANKJP` (`#0,&0A92`) changes only the page of the
target, the other pages keep their bank from port `&31`. A target in `&0000`–`&3FFF` sets pages 0
and 1 to bank 0. A target in page 1 also selects ROM `#3a`. Port `&31` and `&F07D` of the caller
are kept on the stack and restored on return. Interrupts stay enabled.

`[ROM]` The IOCS entries `&0100`–`&01FF` are three bytes each, mostly `RST &18` with an inline
address in bank 3 or bank 6, some `JP` within bank 0.

### Port `&3D`: bank 3a/3b `[SH]`

Port `&3D` is write only. `b2` selects the ROM variant of page 1, bank 3. The value is
mirrored at `&F07D` (SH B1 p.6, SH E6 p.95).

| `b2` | Selected |
|------|----------|
| 1 | `#3a`, normal state |
| 0 | `#3b`, hidden BASIC ROM |

`b1` is listed as select for a Japan ROM at `#4,&8000`–`&BFFF` (SH E6 p.95).

`[ROM]` A program that selects `#3b` writes port `&3D` and `&F07D` together. The interrupt entry
(`#0,&082C`) selects `#3a` for the handler and then writes port `&3D` back from `&F07D`, the port
itself cannot be read. With only the port written, the next interrupt switches back to `#3a`. With
interrupts off the port alone is enough. `[OBS]` `#3b` read in blocks of 256 bytes with interrupts
off, port `&3D` written without `&F07D` and each block copied to page 3 before interrupts are
enabled again, matches the reference image (emulator, original ROM).

Hardware: bank 3 is a 256 Kbit ROM. Its 16 KB window is expanded to 32 KB by the signal
`A16A` (TR 7.2.2 p.225).

### Port `&28`: vertical bank switch of slot 2

Only slot 2 can hold modules larger than 32 KB. 32 KB of the module appear at locations C
and D, the rest is reachable by bank switching (TR 3.13.1 p.135). The switch is I/O port
`&28` (TR 3.3.3 p.53). The port is in the slot 2 range `&28`–`&2F` (TR 7.1.1 p.214).

`[SH]` A write to `&28` selects the bank of S2, range 0–7 (SH E6 p.95). The value format is
not documented in the TR.

A handwritten note on the scanned TR page 53 reads `0` = section 1, `1` = section 2 and
`LD A,&01`, `OUT (&28),A` gives section 2. It is not part of the printed text, and the
author is unknown.

`[ROM]` Each value of `&28` selects a block of 32 KB, in line with the note above. The RAM disk
code counts 16 KB pages (`#3a,&4C88`):

| Output | Value |
|--------|-------|
| Port `&31` `b5` | Slot, 0 = S1, 1 = S2 |
| Port `&31` `b4` | Page, bit 0 |
| Port `&28` | Page / 2, not masked |

The ROM therefore uses `&28` up to `&1F` for 1 MB. The range 0–7 of the SH covers 256 KB. The
code also writes `&28` for S1.

## Slots

### Assignment

| Slot | Location | Page 2 banks |
|------|----------|--------------|
| S1 | A, B | 0, 1 |
| S2 | C, D | 2, 3 |

Slot use by module size (TR 3.13.1 p.135):

| Module size | S1 | S2 |
|-------------|----|----|
| ≤ 16 KB | A | C |
| 32 KB | A, B | C, D |
| ≥ 48 KB | Cannot be used | C, D, plus [Port `&28`](#port-28-vertical-bank-switch-of-slot-2) |

Known modules (TR 3.12.1 p.127, TR 3.3.3 p.53):

| Module | Size | Slot | Location within the bank |
|--------|------|------|--------------------------|
| CE-151 | | S1 only | End of the bank, start not given in the TR |
| CE-155 | | S1 only | `&A000`–`&BFFF` |
| CE-159 | | S1 only | `&A000`–`&BFFF` |
| CE-161 | 16 KB | S1, S2 | `&8000`–`&BFFF` |
| CE-1600M | 32 KB | S1, S2 | `&8000`–`&BFFF`, two banks |
| CE-1620M | 32 KB, EPROM | S1, S2 | `&8000`–`&BFFF`, two banks |

A memory module has at least 4 KB (TR 3.13.1 p.135). When used as extension memory, a
module in S1 or S2 is referred to as `S0` (TR 3.12.1 p.127).

### Slot mapping

`SLOT1MAP` and `SLOT2MAP` make slot memory visible in additional locations of bank 1
(TR 3.12.3 p.132–133). A slot stays reachable in page 2 in all mappings.

`SLOT1MAP`:

| `A` | Slot 1, last half |
|-----|-------------------|
| `&00` | Bank 1, page 2 |
| `&01` | Bank 1, page 2 and page 1 |

`SLOT2MAP`:

| `A` | Slot 2, first half | Slot 2, last half |
|-----|--------------------|-------------------|
| `&00` | Bank 2, page 2 | Bank 3, page 2 |
| `&01` | Also bank 1, page 0 | Bank 3, page 2 |
| `&02` | Also bank 1, page 1, unless used by slot 1 | Also bank 1, page 0 |

The TR text of `SLOT2MAP` says "slot 1" in the function line, the parameters and diagrams
refer to slot 2.

Slot mapping only redirects a page whose bank field in port `&31` is 1. `[OBS]` (emulator, original ROM):
`SLOT1MAP` `&00`, `SLOT2MAP` `&02` and port `&31` = `&03` give RAM in all four pages,
slot 2 last half at `&0000`, first half at `&4000`, slot 1 at `&8000`. `&0000`–`&7FFF` then follows
the vertical bank in port `&28`.

### Changed memory maps `[ROM]`

For a program that maps RAM into page 0 or 1, from the interrupt handling and `BANKCALL`:

- The IOCS entries, `RST &18` and the interrupt entry `&082C` with its vector at `&0321` are in
  page 0. Before an IOCS call, restore a bank select with page 0 = bank 0 and page 3 = bank 0.
- The stack must be in page 3. `BANKJP` and the interrupt entry switch pages while they use the
  stack, and the interrupt entry has no stack of its own.
- The interrupt entry saves port `&31` and `&F07D`, sets port `&3D` = `&04` and port `&31` = `&66`,
  calls `#3a,&4021` and restores both. So it works from any memory map with page 0 = bank 0.
  With RAM in page 0 a program needs its own vector table and entry in page 3 that does the same,
  with `I` pointing to the table.
- The handler enables the SIO interrupt while it runs, so the entry can be entered again on the
  same stack.
- Port `&3C` can stay as it is: with port `&31` = `&66` no page uses bank 1.

## Memory modules

### Types

| Type | INIT letter | Media | Use |
|------|-------------|-------|-----|
| Extension module | `M` `[SH]` | RAM | Extends the main memory |
| Program module | `P` | ROM, RAM | Stores a program |
| File module | `F` | ROM, RAM | Save and load like a disk unit |
| System software module | `S` | ROM, RAM | Machine program started at power-on |

The first 8 bytes of a module identify its type. A ROM module has a fixed type, a RAM module
can be changed by a BASIC command. Each module has one header only, placed in location A or
C (TR 3.13.2 p.135). The header starts at `&8000`, `&A000` or `&B000`, depending on the
module size (SH B1 p.10).

### Segmented RAM module

`INIT "S1:","P",n` (or `"S2:"`) divides a RAM module into a program module (first part) and
extension memory (last part). `n` is the size in KB and a multiple of 2 (TR 5.4 p.166).

Only one module may be segmented. The extension memory, the program module and the RAM disk
must be empty.

### Header layouts

Offsets are from the header start.

| Offset | Program `P` `[SH]` | File `F` | System software `S` | Extension `M` `[SH]` |
|--------|--------------------|----------|---------------------|----------------------|
| `+0` | `&55` | `&55` | `&55` | `&FF` |
| `+1` | Start high, `^ &7F` `[OCR?]` | `&80` | `&00` | `&FF` |
| `+2` | BASIC start, low | Checksum | Execution address, low | `&FF` |
| `+3` | BASIC start, high | Boot flag | Execution address, high | `&FF` |
| `+4` | Module length, high | Jump address, low | `&00` | `&FF` |
| `+5` | BASIC end, low | Jump address, high | `&00` | `&FF` |
| `+6` | BASIC end, high | `&00` | `&00` | `&FF` |
| `+7` | `&80` | `&81` RAM, `&01` write protected `[SH]` | `&82` | `&FF` |
| `+8` | RESERVE area | Logical format, see `iocs-files.md` | System software area | RESERVE area |

Sources: `S` from TR 3.13.3 p.136, `F` from TR 3.3.3 p.55 and SH B1 p.10, `P` and `M` from
SH B1 p.10.

- The TR table for `F` skips offset `+7`.
- `[RESOLVED]` Boot flag of `F`: TR 3.3.3 p.55 boots if the content is `&C3` or `&1B`.
  SH B1 p.10 gives `&C3` for boot and `&00` otherwise. `[ROM]` `SEARCH BOOT` (`#3a,&50EF`) boots
  on `&C3` or `&18`, the opcodes of `JP` and `JR`. Any other value, `&1B` too, does not boot.
  The `&1B` of the TR is taken as a misprint of `&18`.
- Checksum of `F`: negated checksum over `&8000`–`&801F` for a header at `&8000` `[SH]`.
- `SLOTST` `&00E8` `[SH]` tests a header (SH B1 p.10, SH E8 p.116). `A` = bank, `D` = high
  byte of the address, usually `&80`. Result in `A`: `&00` error, `&F0` P, `&F1` F, `&F2` S,
  `&FF` M.
- `[RESOLVED]` `SLOTST`: the SH gives `D` (above). `[ROM]` It takes the address in `IX` (`#3a,&6914`). `&55` with
  `+7` = `&FF` gives `&F0`.
- `[RESOLVED]` SH B1 p.10 heads the extension column `H`. SH E7 p.101 and the `M` of `INIT`
  use `M`. `[ROM]` `INIT` knows only the letters `P`, `M` and `F` (`#3b,&62B0`), so `M` is used.

`[ROM]` Module type at reset and in `SSLOTMP`:

- `SSLOTMP` and `SETPRSLOT` keep no state, they rebuild `&F015`–`&F02A` and `&F050`–`&F05B` from the
  module content.
- Any RAM whose first byte is not `&55` counts as type `M`. An erased module is one, also when
  filled with `&00`. Eight `&FF` bytes are not required.
- If `#2,&8000` in S2 is type `M`, banks 2 and 3 join S0 as 32 KB of user RAM. A file header at
  `#2,&8000` prevents that.
- These routines do not move BASIC. `INIT` does it itself, after a reset `NEW0?` is shown if the S0
  start changed.

### Peripheral ROM module `[SH]`

Peripheral ROMs in page 1 start at `&4000` or `&6000`. At reset, the system detects them by
the ID code (SH B1 p.8). The layout below is for a start at `&4000`.

| Address | Content |
|---------|---------|
| `&4000` | `&43`, ID code |
| `&4001` | `&16`, ID code |
| `&4002` | `JP`, reset |
| `&4005` | `JP`, interrupt |
| `&4008` | `JP`, important routines |
| `&400B` | `JP`, not used |
| `&400E` | `JP`, `AUTORUN.BAS` search |
| `&4011` | Pointer to the device name, e.g. `"COM1:"` |
| `&4013` | Pointer to the token table (`+&0036`) |
| `&4015` | `JP`, file handling |

`&F0AE` holds the modules detected at `&4000`, `&F0AF` those at `&6000`, one bit per bank:
`b6` = bank 1, `b5` = bank 2, ..., `b0` = bank 7 (SH B1 p.8).

`EXROMWK` `&02DF` `[SH]` assigns RAM to a ROM module (SH B1 p.8, SH E8 p.122). `C` = module
number, `DE` = size in bytes. The start address is then in `(&F02E + 2*C)`, the end address is
`(&F02E + 2*C - 2) - 1`.

| `C` | Module |
|-----|--------|
| `&00` | Standard system RAM |
| `&01`–`&07` | ROM bank 1–7, start `&4000` (EXROM1–EXROM7) |
| `&08`–`&0E` | ROM bank 1–7, start `&6000` (EXROM8–EXROME) |
| `&0F` | COM buffer, like `INIT "COM:",size` |
| `&10` | File buffer, like `MAXFILES=n`, `DE` = n × 313 |

`RAMODSET` `&02FA` `[SH]` "set system addresses of RAM modules". `[ROM]` `#0,&163F` is the memory part
of the BASIC command `MODE`, called by `MODE` (`#0,&56C6`) and by the reset if PC-1500 mode was on
(`&F1BC` `b6`, `#0,&0C6E`). It does not set the mode flag, that stays with `MODE`.

| `A` | Effect | Result `A` |
|-----|--------|------------|
| `&00` | PC-1600 layout: `SSLOTMP`, PC-1500 pointers `&F860`–`&F863` reset, `#0,&1EEF` with `A` = 0 | `&00` |
| other | PC-1500 layout, only if `&F02A` = 5 (no extension memory in S0). Not traced further | `&00`, or `&6E` (ERROR 110) |

Not wrapped in the SDK: PC-1500 emulation is out of scope, and alone it leaves the state of `MODE`
half done.

## Work area for slots

### Program load order

These addresses define the order in which a BASIC program is loaded into the banks
(TR 3.12.2 p.128–129).

| Name | Address | Content |
|------|---------|---------|
| `S0MTb` | `&F02A` | First bank of S0 |
| `S1MTb` | `&F016` | First bank of the program module in S1 |
| `S1MBb` | `&F018` | Last bank of the program module in S1 |
| `S2MTb` | `&F020` | First bank of the program module in S2 |
| `S2MBb` | `&F022` | Last bank of the program module in S2 |
| `ADTBL+1` | `&F1D6` | Bank information |
| ... | | |
| `ADTBL+5` | `&F1DA` | Bank information |

The first five values are indices into `ADTBL`. Values `1`–`5` address `ADTBL+1` to
`ADTBL+5`, other values mean unused. `&FE` means that the module is extension memory
(TR 3.12.2 p.129, SH E7 p.97).

`[SH]` Layout of an `ADTBL` byte (SH C1 p.55):

| Bits | Content |
|------|---------|
| `b7` | Bank used by a program module |
| `b6`–`b4` | Physical bank, `AND &70` gives the bank bits of port `&31` |
| `b1`–`b0` | Slot number (0–2) |

`ADTBL` itself is `&F1D5`, this byte holds the slot selected by `TITLE` (0–2). SH calls the
index a logical bank.

`[RESOLVED]` TR 3.12.2 p.128 places the bank in bits 4 and 5 and calls `&00` in these bits
"unused". Its examples show `&01` = bank 0, so the whole byte `&00` means unused. This fits
the SH layout above. `[ROM]` The whole byte `&00` is unused: `SSLOTMP` clears `ADTBL+1` to `+5`
to `&00` (`#3a,&672A`), and `TADCNV` returns "no bank" for `&00` and masks the rest with `&70`
(`#0,&1540`). `b7` is set on the first bank of a program module only, `ADDPROG` takes the slot
table entries from it (`#3a,&6992`). `[OBS]` Codes seen: `&81`, `&11` (CE-1600M in S1, `P`),
`&A2` (CE-161 in S2, `P`), `&01`, `&22`, `&32` (extension memory) (emulator, original ROM).

Extension memory is stacked below the internal RAM in the order of banks 1, 0, 3, 2. A bank
with less than 16 KB is not stacked. Then the largest bank below 16 KB is stacked, others of
that kind are not used (TR 5.4 p.167). `ADTBL+5` is the bank next to the internal RAM:

- TR 3.12.2 p.129 example 1: `ADTBL+3` = bank 0, `ADTBL+4` = bank 2, `ADTBL+5` = bank 3, then
  internal RAM.
- RA p.1, CE-1600M in S1 and CE-1601M in S2, `M` configuration: logical banks 2–5 are physical
  banks 2, 3, 0, 1.

`[ROM]` S0 covers the logical banks from `&F02A` up to 5 without a gap, program parts lie below `&F02A`.
A part of a slot joins last (`#3a,&6A18`), so S0 can start
in S1 with S2 in the middle. Measured with `INIT"S1:","P",8` on a 32 KB module and 32 KB of S2 as
extension memory: `&F029` = `&A0`, `&F02A` = 2, `ADTBL+1` to `ADTBL+5` = `&81`, `&01`, `&22`, `&32`, `&11`.
So a test for S2 in S0 has to read all these banks, not only `&F02A`.

`[RESOLVED]` SH C1 p.55 assigns logical banks 1–4 to physical banks 0–3 and logical bank 5 to
internal memory. This does not fit the two cases above. TR 3.12.2 p.129 example 2, with program
modules, has `ADTBL+5` = `&00` for S0. `[ROM]` The assignment is not fixed. `SSLOTMP` starts at
logical bank 5 (`&F3BC`, `#3a,&671E`). Each bank that joins S0 (`ADDEXT` `#3a,&696D`) or holds a
program (`ADDPROG` `#3a,&6985`) takes the next lower number. If no bank has joined S0 before the
program modules, logical bank 5 stays with S0 and `&00` (`#3a,&6812`). `[OBS]` TR example 2,
CE-1600M in S1 and CE-161 in S2, both `INIT … "P"`: `S0MTb` = `&05`, `S1MTb`–`S1MBb` = `&03`–`&04`,
`S2MTb` = `&02`, `ADTBL+1` to `+5` = `&00`, `&A2`, `&81`, `&11`, `&00` (emulator, original ROM). The
codes match the TR, the order does not: the TR gives S1 `&02`–`&03` and S2 `&04`. The text
layer of the TR reads `B1H` for `ADTBL+2`, the page image shows `81H`.

The slot table in SH C1 p.55 has two values that differ from SH E7 p.97 and the TR. It gives
`&F015` as S2 start (SH E7: `&F01F`) and `&F02B` as S1 end bank (TR, SH E7: `&F018`). This
file uses the SH E7 and TR values.

### Further addresses `[SH]`

| Address | Content |
|---------|---------|
| `&F015`–`&F01E` | S1 management |
| `&F01F`–`&F028` | S2 management |
| `&F029`–`&F02C` | S0 management |
| `&F050`–`&F053` | S1, ROM or write protected only |
| `&F054`–`&F055` | S1, RAM only. `&F055` = size in 2 KB units |
| `&F056`–`&F059` | S2, ROM or write protected only |
| `&F05A`–`&F05B` | S2, RAM only. `&F05B` = size in 2 KB units |
| `&F123`–`&F126` | Coded module configuration, used at reset |
| `&F860`–`&F863` | Modules for PC-1500 mode (`MODE 1`) |

Sources: SH B1 p.9, SH E7 p.97. Details are in `system-ram.md`.

`[ROM]` `&F055` and `&F05B` hold the RAM part of a slot, not the size of the RAM disk. With a file
header they are 0. With a program module they count all RAM of the slot, so also the program part
(`SETRAM` `#3a,&6B52`), and are more than the user RAM.
`SET DISKSIZ` limits the value to `&10` = 32 KB, `INIT` cuts it to the pages kept for user RAM
(`#3a,&4B7D`, `#3a,&4B62`), and `INIT"M"` derives its page count from it (`#3b,&6484`).

## LH-5803 view

Memory seen by the sub-CPU (TR 7.2.3 p.225–226). The selection of `&8000`–`&BFFF` uses the
`PV` signal.

| Addresses | Content |
|-----------|---------|
| `&0000`–`&3FFF` | Same as Z80 page 2, banks 0–3, same access method |
| `&4000`–`&7FFF` | Internal RAM, same as Z80 `#0,&C000`–`&FFFF` |
| `&8000`–`&BFFF` | CE-150 ROM (`PVOUT` = 0) or CE-158 ROM (`PVOUT` = 1) |
| `&C000`–`&FFFF` | ROM, 16 KB (`CS123`) |
