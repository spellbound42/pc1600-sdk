# Printer and Plotter

CE-1600P plotter, CE-1600E Centronics interface. Ports in `ports.md`, work area in
`system-ram.md`.

## Calling the printer IOCS

All routines are in bank 4 and are called with `BANKCALL`, `RST &20` or similar.

After each printer routine call these two addresses. They switch the motor power off and
restore interrupt control. Otherwise the motors may stay on and the keyboard may stop working
(TR 3.7 p.75):

- `#4,&4029`
- `#4,&6777`

## Direct entries

From TR 3.7.1 p.75–76. All registers are destroyed.

| Entry | Name | Input | Output |
|-------|------|-------|--------|
| `#4,&4020` | `PCHEK` | – | `A`, see below |
| `#4,&4023` | `POUT` | `E` = character | `CF` = 1: error or BREAK. `A` = `&00` BREAK, otherwise error code |
| `#4,&4026` | `PKOUT` | As `POUT` per table | |
| `#4,&4029` | `POFF` `[SH]` | – | Motors off |
| `#4,&402C` | `PSTROUT` `[SH]` | `B` = count, `HL` = characters | |

`PCHEK` result (SH B11 p.37, the TR lists the same states):

| Bit | Function |
|-----|----------|
| `b4` | Hardware not reset |
| `b2` | Interrupt keys locked |
| `b1` | Pen change state |
| `b0` | Battery low |

`[OCR?]` The bit positions of `PCHEK` in the TR are not readable from the text layer. The SH
values are used. `[ROM]` The positions are right. `PCHEK` (`#4,&6FAE`) sets `b0` from `b5` of
`MODE` `&F9EF`, `b1` from `b6` (pen change), `b2` from `b5` of `&F9EE` (key lock) and `b4` when
`b7` of `&F9EF` is clear (hardware not initialized). It returns `CF` = 0. `b0` is the low battery
of the SH: `b5` of `&F9EF` is set when the peripheral voltage (`SRA2`, timer IOCS `&1A`) stays
below `&A8` (`#4,&573D`).

## IOCS by number

`CALL #4,&4008`, number in `C`. All registers are destroyed. On error `CF` = 1 and `A` =
BASIC error code. For moves `A` = `&00` means BREAK (TR 3.7.2 p.76–93).

G = graphics mode only, T = text mode only.

| No. | Name | Mode | Function | Input |
|-----|------|------|----------|-------|
| `&00` | `PINIT` | | Initialize work area | |
| `&01` | `PTEXT` | | Text mode. Pen to left, CSIZE 2 | |
| `&02` | `PGRAPH` | | Graphics mode. Pen to left, CSIZE 2, ROTATE 0, pen position = origin | |
| `&03` | `PCSIZE` | | Character size | `A` = 1–9 |
| `&04` | `PCOLOR` | | Colour | `A` = 0–3 |
| `&06` | `PWIDTH` | T | Characters per line. Pen must be at left | `A` = `&10`–`&FF` |
| `&07` | `PLEFTM` | T | Left margin, moves the pen | `A` = characters |
| `&08` | `PPITCH` | | Pitch and line height | `HL` |
| `&09` | `PPAPER` | | Paper type | `A` = `&00` cut sheet, else roll |
| `&0A` | `PSCRL` | | Y printing area | `HL` |
| `&0B` | `PEOL` | | Action on CR | `A` = 0 CR, 1 LF, 2 CR+LF |
| `&0C` | `PZONE` | | Print zone length | `A` = `&08`–`&50` |
| `&0D` | `PPENUP` | | Pen | `A` = `&FF` down, else up |
| `&0E` | `PROTATE` | G | Character rotation | `A` = 0–3 |
| `&0F` | `PLTYPE` | G | Line type | `A` = 0–9, 9 = no line |
| `&10` | `PHOME` | G | Pen to origin, pen up | |
| `&11` | `PSORGN` | G | Pen position = origin | |
| `&12` | `PAMVUP` | G | Absolute move, pen up | `HL`, `B` |
| `&13` | `PRMVUP` | G | Relative move, pen up | `HL`, `B` |
| `&14` | `PAMVDN` | G | Absolute move, pen down | `HL`, `B` |
| `&15` | `PRMVDN` | G | Relative move, pen down | `HL`, `B` |
| `&16` | `PTEST` | | Printing test, ends in text mode | |
| `&17` | `PTAB` | T | Pen to column | `A` |
| `&18` | `ALLOFF` | | Motor power off | |
| `&19` | `PMYRIGHT` `[SH]` | | Characters to the right edge | Output `A` |
| `&1A` | `PCUP` | | Up, characters, pen up | `A` |
| `&1B` | `PCDOWN` | | Down, characters | `A` |
| `&1C` | `PCLEFT` | | Left, characters | `A` |
| `&1D` | `PCRIGHT` | | Right, characters | `A` |
| `&1E` | `PGUP` | | Up, dots | `HL` = 0–2047 |
| `&1F` | `PGDOWN` | | Down, dots | `HL` |
| `&20` | `PGLEFT` | | Left, dots | `HL` |
| `&21` | `PGRIGHT` | | Right, dots | `HL` |
| `&22` | `PCHGPEN` | | Pen change | `A` = `&00` to change position or next, `&01` back |
| `&28` | `PRESET` | | Work area to all-reset state | |
| `&29` | `PCR` | | Pen to left end | |
| `&2A` | `PDIRC` | G | Printing direction | `A` = 0 right, 1 down, 2 left, 3 up `[SH]` |
| `&2B` | `PCRLF` | T | CR+LF, no action in graphics mode | |
| `&2C` | `PMYFD` | T | Lines possible to −Y | Output `HL`, `&FFFF` = roll paper |
| `&2D` | `PPYFD` | T | Lines possible to +Y | Output `HL` |
| `&2E` | `PGETMOD` `[SH]` | | Mode | Output `A`, `&00` text, `&01` graphics |
| `&2F` | `PBOXA` | G | Box, absolute | `HL` |
| `&30` | `PBOXR` | G | Box, relative | `HL` |
| `&31` | `HARESET` | | Hardware reset. `[SH]` Head left, colour 0 | |
| `&32` | `PRESULT` `[SH]` | | With P switch: `A` = 0 BASIC buffer, 1 last result | |
| `&34` | `PPCHR` `[SH]` | | Print a character from code at `(HL)`, length `B` | |

The dot moves return `HL` = dots not moved at the edge. `[SH]` Character moves return the rest
in `B`. One step `[SH]` is 0.2 mm (SH B11 p.39).

### Data blocks

`PPITCH` at `HL`: pitch `HL+0`, line height `HL+1`, `&04`–`&FF`, `&00` = default.

`PSCRL` at `HL`: −Y `HL+0` (2), +Y `HL+2` (2). `&0000` = default.

| Default | Cut sheet | Roll paper |
|---------|-----------|------------|
| −Y | 30 | 1354 |
| +Y | 999 | 999 |

Moves: `HL` = list of X, Y pairs (2 bytes each), `B` = number of pairs (1–6). The pen goes from
the first point through the others. `[SH]` Coordinates are −2048 to 2047.

Boxes: start X, Y, diagonal X, Y, 2 bytes each, −2048 to 2047. The pen ends at the start point.

## Stepper motors `[SH]`

SH B11 p.36–37. The CE-1600P has X, Y and pen motors. One eighth turn moves the paper 0.1 mm.

| | Y | X |
|---|---|---|
| Motor position (0–7) | `&F9F1` high | `&F9F1` low |
| Port `&83` value (9, 8, C, 4, 6, 2, 3, 1) | High | Low |
| Hold counter (6) | `&F9F0` high | `&F9F0` low |
| Increasing position moves | Back | Right |

- Wait about 4700 cycles between steps, with interrupts off.
- At the end send the same value 6 times, then `XOR A`, `OUT (&83),A` to switch off.
- Pen motor: 4 positions (9, C, 6, 3) on port `&82`, position and hold in `&F9F3`.

## Interrupt keys `[SH]`

Read from port `&81`: `b2` paper back, `b1` paper forward, `b0` pen change. Port `&80` masks
single keys. `b5` of `&F9EE` locks all. `b5` of `&F9F8` stops the head moving to the middle
(SH B11 p.41).

## Centronics interface CE-1600E `[SH]`

SH B10 p.34–35. Device name `LPT2:`. ROM at `#4,&6000`–`&7FFF`, floppy at
`#5,&4000`–`&5FFF`. No cassette interface.

`CALL #4,&6008`, number in `C`:

| No. | Name | Function |
|-----|------|----------|
| `&00` | `PAOUT` | Send control code |
| `&01` | `PASTROUT` | Send `B` codes from `(DE)` |
| `&02` | `EXPRM` | Pulse for printer hardware reset |
| `&03` | `PAPRT` | Print `B` codes from `(DE)`, with tab and `PCONSOLE` handling |
| `&04` | `PAXON` | Send XON (`&11`) |

`[CONFLICT]` `PAOUT`: the SH prints the code in `C`, which also holds the number. The register
is unclear. The ROM of the CE-1600E is not available, `#4,&6000` of the CE-1600P ROM is plotter
code.

BASIC commands have entry points for own extensions. With `b7` of `&FE78` set, each calls the
routine at `&FE7A`. The stack then holds:

| Value | Command |
|-------|---------|
| `&6026` | `PCONSOLE` |
| `&6029` | `PZONE` |
| `&602C` | `INIT` |
| `&602F` | `LF` |
| `&6032` | `TAB` |
| `&6035` | `LPRINT` |
| `&6038` | `LLIST` |

Character sets: `&FE74` = `&00` standard. A value `&01`–`&0F` selects one of 15 tables in ROM.
For an own table of 128 bytes (SH B10 prints "80 Bytes", read as hexadecimal), put its address in `&FE75` and bank + `b7` in `&FE74`.
