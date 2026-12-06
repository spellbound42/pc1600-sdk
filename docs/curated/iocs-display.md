# Display

LCD routines, direct access to the LCD and the character set. Work area in `system-ram.md`.

The LCD has 156 × 32 dots and a status line of 16 symbols (TR 7.3 p.226). In character mode
the screen has 4 lines of 26 columns, column 0–25, line 0–3 (TR 3.1.1 p.12–14).

The LCD routines display on one line only. Text does not continue on the next line
(TR 3.1.1 p.12).

## Text routines

From TR 3.1.1 p.14–19. Routines marked `[SH]` are from SH B5 p.18–19.

| Entry | Name | Input | Output | Affected |
|-------|------|-------|--------|----------|
| `&0100` | `PRTANK` | `A` = character | `CF` = 1: right most column reached, cursor stays and is off | `AF`, `CRSRX`, `CRSRT` |
| `&00EB` | `PRTASTR` | `DE` = string, `A` = end code, not shown | `DE` = last shown + 1. `CF` as above | `AF`, `DE`, `CRSRX`, `CRSRT` |
| `&0103` | `PRTDBL` `[SH]` | `DE` = double character | | |
| `&0106` | `PRTASTR0` `[SH]` | `DE` = string ending in `&00`, normal matrix only | | |
| `&00F1` | `PRTBSTR` `[SH]` | `DE` = string, `A` = end code | | |
| `&0163` | `PRTBSTR0` `[SH]` | `DE` = string ending in `&00` | | |
| `&013F` | `ERSSTR` | `B` = spaces. `A` = 0: `D` = X, `E` = Y. `A` = 1: `DE` = X, `HL` = Y (graphics) | `CF` = 1: not all shown, `B` = rest | `AF`, `BC`, `DE` |
| `&011B` | `RVSCHR` | `D` = X, `E` = Y, `A` = number of characters | `CF` = 1: out of range. Cursor off | |
| `&0115` | `CRSRSET` | `D` = X, `E` = Y | `CF` = 1: out of range | `AF`, `CRSRX`, `CRSRY` |
| `&0118` | `CRSRPOS` | – | `D` = X, `E` = Y | `DE` |
| `&011E` | `CRSRSTAT` | `A` = type | – | `CRSRT` |
| `&0109` | `SETANK` | – | Character mode, cursor to (0,0). `[SH]` Cursor cleared, 8×6 matrix | `CRSRX`, `CRSRY` |
| `&010C` | `DBLMATR` `[SH]` | – | 16×8 matrix if possible, home, cursor cleared | |
| `&010F` | `LWIDTH` `[SH]` | `A` OR `&01`: 40 characters, otherwise 26 | Home, cursor cleared | |

Cursor types: `&00` off, `&01` underline, `&02` blinking square, `&03` blinking space.

`[ROM]` Entries in `#6`, `[OBS]` checked (emulator, original ROM):

- `PRTBSTR` ends at the end code only, `&00` is shown as a space.
- `RVSCHR` (`#6,&83B1`) checks X against 39 in the normal matrix and 18 in the double matrix, whatever
  the line width. Y against 3, or 1 in the double matrix. `CRSRSET` (`#6,&8357`) checks X against 25, or
  39 with `b1` of `&F05D` set.
- `[RESOLVED]` `LWIDTH`: SH B5 p.18 gives 40 characters for `A` OR `&01`. `[ROM]` `#6,&8341` clears `A` (home, `#6,&8321`) before `AND &01`, so `b1` of `&F05D`
  stays 0: always 26 characters. The ROM calls it only at reset (`#0,&0C1F`).

## Screen routines

From TR 3.1.1 p.16–17, p.27.

| Entry | Name | Input | Note | Affected |
|-------|------|-------|------|----------|
| `&0112` | `CLS` | – | Cursor off. `[SH]` Status symbols stay | – |
| `&00E5` | `BSPCTR` | `A` = `&01` on, `&00` off | Enable or disable the LCD | `AF` |
| `&012D` | `UPSCRL` | – | Scroll up, clear bottom line, cursor off | – |
| `&0130` | `DWNSCRL` | – | Scroll down, clear top line, cursor off | – |
| `&0142` | `INS1LN` | `A` = line (0–3) | Insert blank line, cursor off | `AF` |
| `&0145` | `ERS1LN` | `A` = line (0–3) | Clear line, line stays | `AF` |
| `&015D` | `SAVELCD` | `DE` = address, `A` = line | Save 156 bytes | `AF`, `DE` |
| `&0160` | `LOADLCD` | `DE` = address, `A` = line | Load 156 bytes | `AF`, `DE` |
| `&0157` | `CPY1500LCD` | – | Copy line 4 and status to the PC-1500 display RAM | – |

`CPY1500LCD` target: LH-5803 addresses `&7600`–`&764F`, `&7700`–`&774F`.

## Graphics routines

Coordinates are 16-bit two's complement, −32768 to 32767. Visible dots are X = 0–155 and
Y = 0–31. Parameters are in the work area (TR 3.1.1 p.19–26):

| Name | Address | Content |
|------|---------|---------|
| `X1POS` | `&F08E` (2) | X, start |
| `Y1POS` | `&F090` (2) | Y, start |
| `X2POS` | `&F092` (2) | X, end |
| `Y2POS` | `&F094` (2) | Y, end |
| `DOTSOP` | `&F096` | Operation |
| `LINPTN` | `&F097` (2) | Line pattern |
| `GCRSRX` | `&F099` (2) | Graphics cursor X |
| `GCRSRY` | `&F09B` (2) | Graphics cursor Y |

`DOTSOP`: `&00` set, `&01` reset (or OR for patterns), `&02` invert (XOR).

| Entry | Name | Input | Output | Affected |
|-------|------|-------|--------|----------|
| `&0127` | `DOTSET` | `X1POS`, `Y1POS`, `DOTSOP` | – | `AF`, `LINPTN`, `DOTSOP` |
| `&012A` | `DOTREAD` | `X1POS`, `Y1POS` | `A` = `&01` dot on, `&00` off or out of range | `AF` |
| `&0121` | `LINE` | Positions, `DOTSOP`, `LINPTN` | `X1POS`, `Y1POS` = end. `LINPTN` rotated | `AF`, `BC`, `DE`, `HL` |
| `&0124` | `BOX` | As `LINE` | Filled box. As `LINE` | `AF`, `BC`, `DE`, `HL` |
| `&014B` | `GCRSRSET` | `DE` = X, `BC` = Y | – | `GCRSRX`, `GCRSRY` |
| `&0148` | `GCRSRPOS` | – | `DE` = X, `BC` = Y | `DE`, `BC` |
| `&014E` | `PRTGCHR` | `A` = character, `DOTSOP` | Graphics cursor + 6 | `AF`, `GCRSRX` |
| `&00EE` | `PRTGSTR` | `DE` = string, `A` = end code, `DOTSOP` | `DE` = last + 1 | `DE`, `AF`, `GCRSRX` |
| `&0151` | `PRTGSTR0` `[SH]` | `DE` = string ending in `&00` | | |
| `&0154` | `PRTGPTN` | `A` = dots, `DOTSOP` | Graphics cursor + 1 | `AF`, `GCRSRX` |
| `&015A` | `GPTNREAD` | – | `A` = 1×8 dots, downward. Dots off screen = 0 | `AF` |

`[RESOLVED]` `DOTSET`: TR p.19 reads the operation from `DOTSOP`, SH B5 p.20 from `A`. `[ROM]` The SH is
right: `#6,&8D4E` stores `A` in `DOTSOP`, then sets the high byte of `LINPTN` to `&FF` and draws one
dot. The TR example on p.20 sets only `DOTSOP`. `[OBS]` Checked (emulator, original ROM).

`[RESOLVED]` Range: TR p.20, nothing happens outside X 0–155, Y 0–31. `[ROM]` `#6,&8EB5` accepts X
0–239 (`&EF`) and Y 0–31. X 156–239 is LCD RAM that is not visible: `DOTSET` writes it, `DOTREAD`
reads it back. `[OBS]` Checked for `DOTSET` and `DOTREAD` (emulator, original ROM).

`[OBS]` `PRTGSTR` returns the address of the end code in `DE`. `PRTGPTN` and `GPTNREAD` put `b0` at the
graphics cursor, `b7` 7 dots below. A character from `PRTGCHR` at (0,0) has the dots of text cell
(0,0) (emulator, original ROM).

Example, same as `LINE(-5,-3)-(100,50),,&ADA9` (TR p.21):

```
POKE &F08E,&FB,&FF,&FD,&FF,&64,&00,&32,&00
POKE &F096,&00,&A9,&AD
CALL &0121
```

## Status symbols

| Set | Line `[SH]` | RAM `[SH]` | `b7` | `b6` | `b5` | `b4` | `b3` | `b2` | `b1` | `b0` |
|-----|-------------|------------|------|------|------|------|------|------|------|------|
| 0 | 7 | `&F64E` | DEF | I | II | III | SMALL | | SHIFT | BUSY |
| 1 | 6 | `&F64F` | | RUN | PRO | RESERVE | | RAD | G | DE |
| 2 | 4 | `&F3C6` | KBII | | | | S | | CTRL | Low battery |

| Entry | Name | Input | Output | Affected |
|-------|------|-------|--------|----------|
| `&0139` | `SMBLREAD` | `B` = set | `A` = bits | `AF` |
| `&013C` | `SMBLSET` | `B` = set, `A` = bits | – | |
| `&020E` | `STATSYMGET` `[SH]` | `A` = line (4, 6, 7) | `A` = bits | |
| `&0211` | `STATSYMSET` `[SH]` | `A` = line, `B` = bits | – | |

Source: TR 3.1.1 p.18, SH B5 p.16, p.19.

`[RESOLVED]` `[ROM]` The RAM address of set 2 is `&F3C6`, as in SH E7: `STATSYMGET` reads it at `#6,&820C`,
`STATSYMSET` writes it at `#6,&8257`. SH B5 gives `&F3C7`, which is the start of the default FCB in the
TR.

## Character set

From TR 3.1.2 p.28, SH B5 p.21.

| Codes | Table | Note |
|-------|-------|------|
| `&00`–`&1F` | `&F061`, bank `&F063` | Only with `b3` of `&F05D` set. Otherwise space, `&1E` = insert mark |
| `&20`–`&7F` | ROM bank 6 | Fixed |
| `&80`–`&FF` | `&F064`, bank `&F066` | Can be changed |

Each character has 6 bytes in `GPRINT` format. Table addresses must be above `&8000`.

`[RESOLVED]` `CGSET80`: SH B5 p.19 takes the bank in `A`. `[ROM]` `#6,&898A` starts with `LD A,D` / `OR E` to test `DE` = 0 and loses the bank
in `A`: `&F066` gets `D OR E`. With `DE` = 0 it sets the normal table `&AFE4` with bank 0, while
`CGNORM80` sets bank 6. Write `&F066` after the call. `[OBS]` Checked (emulator, original ROM).

| Entry | Name | Input |
|-------|------|-------|
| `&0133` | `CGMODE` | `A` = 0 PC-1600, 1 PC-1500 |
| `&0136` | `CGSET80` `[SH]` | `A` = bank, `DE` = table for ≥ `&80` |
| `&020B` | `CGNORM80` `[SH]` | Normal table for ≥ `&80` |

## Direct LCD access `[SH]`

The LCD routines may be too slow for some uses. The TR advises against direct I/O access
(TR 3 p.12). From SH B5 p.16–18.

The screen has two blocks, each with 8 lines and 64 columns:

| y | x `&00`–`&3F` | x `&40`–`&7F` | x `&80`–`&BF` | x `&C0`–`&FF` |
|---|---------------|---------------|---------------|---------------|
| `&00`–`&07` | I line 0 | II line 0 | I line 4 | II line 4 |
| `&08`–`&0F` | I line 1 | II line 1 | I line 5 | II line 5 |
| `&10`–`&17` | I line 2 | II line 2 | I line 6 | II line 6 |
| `&18`–`&1F` | I line 3 | II line 3 | I line 7 | II line 7 |

Bytes from x = `&9C` are not visible. The bytes at x = `&FF` of block II, lines 4, 6, 7 hold
the status symbols.

| Ports | Block |
|-------|-------|
| `&50`–`&53` | I+II |
| `&54`–`&57` | II |
| `&58`–`&5B` | I |

| Port | Use |
|------|-----|
| `&50`, `&54`, `&58` | Control, write |
| `&51`, `&55`, `&59` | Busy test, read. `b7` = 0: ready |
| `&52`, `&56`, `&5A` | Data, write |
| `&57`, `&5B` | Data, read |

Control values:

| Value | Function |
|-------|----------|
| `&3E` | Display off |
| `&3F` | Display on |
| `&40`–`&7F` | Select column `&00`–`&3F` |
| `&B8`–`&BF` | Select line 0–7 |
| `&C0`–`&FF` | Hardware scrolling `&00`–`&3F` |

- After selecting the line and column, the first read is invalid.
- X increments automatically on read and write.
- Test busy before each `OUT`, or wait at least 60 cycles.
- `[ROM]` The ROM tests busy for I+II with `&59` and `&55`, not with `&51`, see `ports.md`.
- During a display routine the interrupt must not access the LCD. Use `DI` or set `b1` of
  `&F05E`.
- `&F05C` holds the line now at the top left. Absolute line:
  `OUT &50,((rel_line + PEEK &F05C) AND &07) OR &B8`.
