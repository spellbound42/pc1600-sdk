# System RAM

Work area of the PC-1600, sorted by address. Slot management and banking are explained in
`memory.md`.

The work area is `#0,&F000`–`&FFFF`. The LH-5803 sees it at `&7000`–`&7FFF`
(TR 6.1 p.196).

Most entries come from SH E7 p.97–114, which has the only complete list. An entry without a
source tag on its section is from that list and counts as `[SH]`. TR citations are given
where the TR confirms or adds to it. Unknown addresses are not listed.

**Notation:** `(2)` after an address is a 16-bit value, low byte first. `(2P)` is the
PC-1500 notation: high byte first, `b15` inverted. Block C uses this notation
(TR 6.1 p.197).

## Overview

From TR 6.1 p.196.

| Block | Addresses | Content |
|-------|-----------|---------|
| A | `&F000`–`&F05B` | Slot and pointer management |
| A | `&F05C`–`&F1B1` | IOCS work |
| A | `&F1B2`–`&F21C` | Interpreter work I |
| A | `&F21D`–`&F31C` | Edit buffer (256 bytes) |
| A | `&F31D`–`&F3C6` | Interpreter work II |
| A | `&F3C7`–`&F4FF` | Default FCB (313 bytes) |
| A | `&F500`–`&F5FF` | Z80 stack (256 bytes) |
| B | `&F600`–`&F64F` | PC-1500 display memory |
| B | `&F650`–`&F6FF` | Fixed variables |
| B | `&F700`–`&F74F` | PC-1500 display memory |
| B | `&F750`–`&F7FF` | Fixed variables |
| C | `&F800`–`&FBFF` | Same use as PC-1500 |
| D | `&FC00`–`&FCAF` | RAM file work |
| D | `&FCB0`–`&FF20` | Interpreter work III |
| E | `&FF21`–`&FFFF` | Reserved by system, used by CE-1F01A |

`[RESOLVED]` SH E7 p.114 places `WAKE$(1)` at `&FF20`–`&FF3F`, inside block E of the TR. `[ROM]`
The SH is right. `WAKE$(1)=` (`#3a,&6D90`) copies up to 32 characters to `&FF20`. At power-on by
the CI signal the reset loads `&FF20`–`&FF3F` into the key buffer (`#0,&0D89`), as it loads
`WAKE$(0)` from `&FF00` at power-on by the wakeup timer.

## Work area expansion

The work area grows downward from `&F000`, down to `&C000` at most (TR 6.2 p.197). The
pointers below hold the start of each area. From top to bottom the areas are EXROM1–EXROME,
communication buffer, file buffer. The variables area follows in 256-byte units below that.

An area is reserved if its pointer differs from the pointer of the next higher area. For
`EXROM1` compare with `&F000` (TR 6.2 p.199).

| Pointer | Address | Area | Note |
|---------|---------|------|------|
| – | `&F02E` (2) | Standard system RAM `[SH]` | |
| `PTR1` | `&F030` (2) | EXROM1 | |
| `PTR2` | `&F032` (2) | EXROM2 | |
| `PTR3` | `&F034` (2) | EXROM3 | CE-1F01A |
| `PTR4` | `&F036` (2) | EXROM4 | CE-1600P, not expanded. SH also names CE-1600E |
| `PTR5` | `&F038` (2) | EXROM5 | CE-1600F, 1065 bytes. `[ROM]` `EXROMWK` adds 1 byte to area 5 (`#0,&1AA2`): CE-1600F asks for `&0428`, without it 1 byte stays |
| `PTR6` | `&F03A` (2) | EXROM6 | |
| `PTR7` | `&F03C` (2) | EXROM7 | |
| `PTR8` | `&F03E` (2) | EXROM8 | |
| `PTR9` | `&F040` (2) | EXROM9 | |
| `PTRA` | `&F042` (2) | EXROMA | |
| `PTRB` | `&F044` (2) | EXROMB | CE-1600P |
| `PTRC` | `&F046` (2) | EXROMC | CE-1600P cassette |
| `PTRD` | `&F048` (2) | EXROMD | |
| `PTRE` | `&F04A` (2) | EXROME | |
| `PTRF` | `&F04C` (2) | Communication buffer | `FBBP`, `INIT "COMn:",m` |
| `PTRG` | `&F04E` (2) | File buffer | `FCBPTR`, `MAXFILES`, 313 bytes per file |

Sources: TR 6.2 p.198–199, TR 6.3 p.200.

The EXROM3 area can hold machine language if no CE-1F01A is connected. Set `A` = size and
`CALL &02DD,A`, `A` = 0 releases it (TR 6.2 p.199).

## `&F000`: Slot management and LH-5803 registers

| Address | Content |
|---------|---------|
| `&F002` | LH-5803 mode. `b4` = parameter passing |
| `&F004` | LH-5803 flags. `b4` H, `b3` V, `b2` Z, `b1` IE, `b0` C |
| `&F005` | LH-5803 `A` / Z80 `A`, error code |
| `&F006` (2) | `X` / `HL` |
| `&F008` (2) | `Y` / `DE` |
| `&F00A` (2) | `U` / `BC` |
| `&F00C` (2) | `PC` |
| `&F00E` | `b0` = `PV` |
| `&F00F` (2) | `IX` |
| `&F011` (2) | `IY` |
| `&F015` | S1 start high |
| `&F016` | S1 first logical bank `S1MTb`. `&FE` = extension, `&FF` = unused (TR 3.12.2 p.128) |
| `&F017` | S1 end high |
| `&F018` | S1 last logical bank `S1MBb` (TR 3.12.2 p.128) |
| `&F019` (2) | S1 BASIC start |
| `&F01B` | S1 logical bank of BASIC start |
| `&F01C` (2) | S1 BASIC end |
| `&F01E` | S1 logical bank of BASIC end |
| `&F01F`–`&F028` | S2, same layout. `&F020` = `S2MTb`, `&F022` = `S2MBb` |
| `&F029` | S0 start high |
| `&F02A` | S0 first logical bank `S0MTb` (TR 3.12.2 p.128) |
| `&F02B` | S0 logical bank of BASIC start |
| `&F02C` | S0 logical bank of BASIC end |
| `&F02D` | `FBNO`, `MAXFILES` value (TR 6.3 p.200) |
| `&F050` | ROM program module S1, start high |
| `&F051` | Length high |
| `&F052` (2) | BASIC start |
| `&F054` | S1 RAM start high |
| `&F055` | S1 RAM size in 2 KB units |
| `&F056` | ROM program module S2, start high |
| `&F057` | Length high |
| `&F058` (2P) | BASIC start |
| `&F05A` | S2 RAM start high |
| `&F05B` | S2 RAM size in 2 KB units |

## `&F05C`: Display

Sources: TR 3.1.2 p.28, TR 3.4.2 p.61, TR 6.3 p.200.

| Address | Name | Content |
|---------|------|---------|
| `&F05C` | `DSPLPTR` | LCD display start line |
| `&F05D` | `LCDWK1` | `b4` blink speed (1 = double). `b3` 1 = user font for `&00`–`&1F`. `b2` 1 = PC-1500 font. `b0` fixed 0 |
| `&F05E` | `LCDWK2` | `b1` 1 = no LCD access in interrupt. `b0` = cursor on in blink |
| `&F05F` | `CRSRY` | Cursor Y |
| `&F060` | `CRSRX` | Cursor X |
| `&F061` (2) | `CTRCGA` | Font table for codes `&00`–`&1F`, address must be above `&8000` |
| `&F063` | `CTRCGB` | Bank of that table |
| `&F064` (2) | `UPACGA` | Font table for codes `&80`–`&FF`, address must be above `&8000` |
| `&F066` | `UPACGB` | Bank of that table |
| `&F067` | `CRSRT` | Cursor type: `&00` off, `&01` underline, `&02` square, `&03` space |
| `&F068` | `CBLCTR` | Cursor blink counter |
| `&F069`–`&F078` | | Dot pattern saved under the cursor |

`[RESOLVED]` TR 6.3 p.200 swaps the descriptions of `&F05F` and `&F060`. TR 3.1.2 p.28 and
SH E7 agree with the table above. `[ROM]` The table is right. The cursor drawing (`#6,&8553`) takes
`&F060` times 6 as the dot column and adds `&F05F` to `DSPLPTR` for the LCD line.

## `&F079`: Keyboard I

Sources: TR 3.2.2 p.37, TR 3.4.2 p.61, TR 6.3 p.200, SH E7 p.99.

| Address | Name | Content |
|---------|------|---------|
| `&F079` | `KEYWK1` | See below |
| `&F07A` | `KEYWK2` | See below |
| `&F07B` | `KEYWK3` | `b3` KEYSTAT 2 `[SH]`, `b2` disable OFF key, `b1` disable auto power-off, `b0` KEYSTAT 1 `[SH]`, the SH prints `b1` twice. `[ROM]` `KEYAUX` (`#6,&941E`) sets `b3` for RS-232C and `b0` for the sub-CPU as key source, which confirms `b0` |
| `&F07C` | | Keys for KEYSTAT 1/2. `b7` cursor down, `b6` cursor up, `b0` OFF `[SH]`. The SH writes Pf-U, Pf-0 (Pfeil unten, Pfeil oben). `[ROM]` `#6,&927B`, `&9291` |
| `&F07D` | | Copy of port `&3D` `[SH]` |
| `&F07E` | | Mask for timer interrupt `[SH]` |
| `&F07F` | | Key buffer write pointer (`&00`–`&3F`), `b7` = buffer full |
| `&F080` | | Key buffer read pointer. Equal to write pointer = empty |
| `&F081` | | Last key pressed `[SH]` |
| `&F082` | | Repeat counter `[SH]` |
| `&F083` | | Last key code returned |
| `&F084`–`&F086` | | Key code table for SHIFT |
| `&F087`–`&F089` | | Key code table for KBII |
| `&F08A`–`&F08C` | | Key code table for SHIFT-KBII |

Each table has the address first, then the bank (TR 3.2.6 p.39, SH E7 p.99). `[RESOLVED]`
TR 3.2.2 p.37 has the bank first. The TR prints `&F089` for the bank of the SHIFT-KBII table
on p.39, the position says `&F08C`. `[ROM]` Address first, bank third, `&F08C` for SHIFT-KBII:
`KEYCONV` reads them so (`#3a,&4947`), and `KEYNORM` writes them so (`&0217`, `#6,&94D4`).

`&F079` bits:

| Bit | Function |
|-----|----------|
| `b7` | Disable key code conversion in `KEYGET` |
| `b6` | Repeat pitch, 1 = fast |
| `b5` | 1 = repeat same key code too |
| `b4` | Repeat delay, 0 = long (1 s), 1 = short (0.8 s) |
| `b3` | Repeated keys, 0 = except special keys, 1 = all |
| `b2` | Key repeat on |
| `b1` | Key click on |
| `b0` | Disable key scan interrupt |

`&F07A` bits:

| Bit | Function |
|-----|----------|
| `b4` | Forced return from `KEYGET` (SH: `ALARM$` interrupt while waiting for a key) |
| `b3` | No key port access in interrupt |
| `b2` | `KEYGET` running |
| `b1` | Key code ≥ `&80` `[SH]` |
| `b0` | Key bounce processing |

## `&F08D`: Display II, entry points, ROM bits

| Address | Name | Content |
|---------|------|---------|
| `&F08D` | | Copy of port `&3C` |
| `&F08E` (2) | `X1POS` | Line x1 (TR 3.1.2 p.28) |
| `&F090` (2) | `Y1POS` | Line y1 |
| `&F092` (2) | `X2POS` | Line x2 |
| `&F094` (2) | `Y2POS` | Line y2 |
| `&F096` | `DOTSOP` | Dot operation: `&00` set, `&01` OR/reset, `&02` XOR/invert |
| `&F097` (2) | | LINE dot pattern |
| `&F099` (2) | | Gcursor x |
| `&F09B` (2) | | Gcursor y |
| `&F09D`–`&F0A1` | | Display routines entry |
| `&F0A2`–`&F0A6` | | Print routines entry |
| `&F0A7`–`&F0AB` | | Keyboard routines entry |
| `&F0AC` (2) | | Auto power-off counter. `[ROM]` `&04B0` half seconds, set by `KEYGET`, counted only while `KEYGET` waits (`b2` of `&F07A`) and `b1` of `&F07B` is clear (`#3a,&424F`) |
| `&F0AE` (2) | | Connected PC-1600 peripherals, see `memory.md` |
| `&F0B0` (2) | | PC-1500 peripherals |
| `&F0B2` (2) | | ROM interrupt mask 0 |
| `&F0B4` (2) | | ROM interrupt mask 1. `b7` of `&F0B5` enables the 0.5 s user interrupt (TR 3.4.1 p.60) |
| `&F0B6` (2) | | ROM interrupt mask 2. `b7` of `&F0B7` enables the 1/64 s user interrupt (TR 3.4.1 p.60) |
| `&F0B8` | | Battery test counter |
| `&F0B9` (2) | | Empty peripheral batteries. `b7` of `&F0B9` = internal battery |
| `&F0BB` | | `&01` = no OFF key during print |

### User interrupts and vectors

Each entry is a bank byte and an address (TR 3.4.1 p.60). The bank bytes need `b7` and `b6`
set, so bank OR `&C0` (SH B3 p.14).

| Bank | Address | Interrupt (TR) | Interrupt (SH) |
|------|---------|----------------|----------------|
| `&F0BC` | `&F0BD` (2) | 1/64 s timer | User interrupt 2 |
| `&F0BF` | `&F0C0` (2) | 0.5 s timer | User interrupt 1 |
| `&F0C2` | `&F0C3` (2) | Alarm1 timer | `ON TIME$` |
| `&F0C5` | `&F0C6` (2) | Alarm2 timer | `ALARM$` |
| `&F0C8` | `&F0C9` (2) | Wakeup timer | `WAKE$(0)` |

`[ROM]` The reset installs default handlers for the three timers (`#0,&0C35`–`&0C4F`): `#0,&0FB7`
sets `b7` of `&F127` (wakeup), `#0,&0FBD` sets `b6` (alarm1), `#0,&0FC3` sets `b5` (alarm2) and
`b4` of `&F07A`, which ends a waiting `KEYGET`. `[OBS]` Checked (emulator, original ROM).

| Address | Content |
|---------|---------|
| `&F0CB` | Bank of the APOTEST routine |
| `&F0CC` (2) | Address of the APOTEST routine |
| `&F0CE`–`&F0D0` | `RST &08` |
| `&F0D1`–`&F0D3` | `RST &28` |
| `&F0D4`–`&F0D6` | `RST &30`, `JP` by the user (TR 5.13 p.186) |
| `&F0D7`–`&F0D9` | `RST &38`, `JP` by the user (TR 5.13 p.186) |
| `&F0DA` (2) | Stack pointer at auto power-off. `[ROM]` Written by `APO` (`#0,&0B88`) |
| `&F0DC` | Bank of the BASIC interpreter start |
| `&F0DD` (2) | Address of the BASIC interpreter start |

## `&F0DF`: Keyboard II and timer

| Address | Content |
|---------|---------|
| `&F0DF`–`&F11E` | Key buffer (TR 3.2.2 p.37) |
| `&F11F` | Bank of the key code table (TR 3.2.2 p.37) |
| `&F120` (2) | Address of the key code table |
| `&F122` | Japan mode. `b1` = ROM `#4,&8000` (`OUT (&3D),2`), `b0` = 16×8 matrix ok |
| `&F123` | S1 module code. `b7`–`b4` = start address `b15`–`b12`. `b3`–`b0`: `0` P, `1` F, `2` S, `&F` M |
| `&F124` | S1 header checksum |
| `&F125`–`&F126` | S2, same as `&F123`–`&F124` |
| `&F127` | Timer interrupt request for BASIC. `b7` `WAKE$(0)`, `b6` `ON TIME$`, `b5` `ALARM$`. `[ROM]` Set by the default handlers of `&F0C2`–`&F0C8`, see below |
| `&F12A` | Set interrupts, copy of the `SWMSK` mask. `[ROM]` `b7` `WAKE$(0)`, `b6` `ON TIME$`, `b5` `ALARM$`, `b1` 0.5 s, `b0` KEYSTAT 1. SH: `b3` `ON TIME$`, `b1` KEYSTAT 1 |
| `&F12B` | Signals. `b3` hour signal, `b2` wake beep, `b1` wake, `b0` `WAKE$(1)` |
| `&F12C` | `b0` = `ON ADIN` interrupt set. `[ROM]` `b3`–`b2` = `SWAB` value |
| `&F12D` | `ON ADIN` lower limit |
| `&F12E` | `ON ADIN` upper limit |

## `&F12F`: Serial interfaces

| Address | Content |
|---------|---------|
| `&F12F`–`&F131` | SETCOM COM1 |
| `&F132`–`&F134` | SETCOM COM2 |
| `&F135`–`&F137` | INIT string I |
| `&F138`–`&F13A` | INIT string II |
| `&F13B` | PCONSOLE line length COM1 |
| `&F13C` | PCONSOLE line length COM2 |
| `&F13D` | PZONE COM1 |
| `&F13E` | PZONE COM2 |
| `&F13F` | `[ROM]` `b5` a byte is kept in `&F157`, `b3`–`b2` EOL COM2, `b1`–`b0` EOL COM1 (see `iocs-serial.md`) |
| `&F140` (2) | Buffer start |
| `&F142` (2) | Buffer end |
| `&F144` (2) | Read pointer |
| `&F146` (2) | Write pointer |
| `&F148` | SNDSTAT COM1 |
| `&F149` | Send timeout COM1 |
| `&F14A` | Send timeout COM2 |
| `&F14B` | RCVSTAT COM1 |
| `&F14C` | Receive timeout COM1 |
| `&F14D` | Receive timeout COM2 |
| `&F14E` | `b6` SETDEV COM2, `b2` PO, `b0` KI |
| `&F14F` | `b5` RTS on, `b3` SNDBRK, `b1` DTR on |
| `&F150` | Receive error. `b7` BRK, `b2` buffer full, `b1` timeout |
| `&F151` | `b3` XOFF received, `b0` word length 7 + SHIFT IN |
| `&F152` | `b7` XON sent, `b6` SHIFT OUT received, `b3` XOFF sent |
| `&F156` | Timeout counter, counts up at 0.5 s |
| `&F158`–`&F17F` | Standard receive buffer |

## `&F182`: Plotter I

| Address | Name | Content |
|---------|------|---------|
| `&F182` | `PITCHX` | Character pitch |
| `&F183` | `PITCHY` | Line spacing |
| `&F184` | `COLORP` | `b3`–`b0` pen colour. TR: `b7`–`b4` must not be changed. SH: `b4` = LLINE type 20 |
| `&F185` | `WIDTH` | Characters per line |
| `&F186` | | Lcursor/tab `[SH]` |
| `&F187` | `FLAGA` | End of line, see below |
| `&F188` (2) | `CUSZ` | Scissoring counter (TR). Paper position y in 0.1 mm (SH) |
| `&F18A`–`&F18C` | | Jump for system routines `[SH]` |
| `&F18F` (2) | `SZXR` | X right scissoring limit (TR). Max. x position (SH) |
| `&F191` (2) | `SZX` | X left scissoring limit (TR). Min. x position (SH) |
| `&F193` | | Value of port `&80` `[SH]` |
| `&F194` | `INZONE` | Pen position, characters from the left end |
| `&F195` (2) | | Saved x position for pen change `[SH]` |

`[RESOLVED]` `&F18B` is LLINE x difference and `&F18D` LLINE y difference in SH E7 p.102, but
`&F18A`–`&F18C` is also a jump there. `[ROM]` Both, one after the other. The plotter IOCS
(`#4,&5098`) writes `JP` and the routine address to `&F18A`–`&F18C` and calls it. The line routine
(`#4,&5A88`) then uses the area as work: `&F18A` direction bits, `b0` = axes swapped, `&F18B` (2) the
larger, `&F18D` (2) the smaller of the two doubled differences. The SH names fit only without
swap.

`&F187` (TR 6.3 p.201):

| `b6` | `b5` | Line end |
|------|------|----------|
| 1 | 1 | LF |
| 1 | 0 | CR+LF |
| 0 | 1 | CR |

SH E7 p.102 gives `b7` = LF and `b6` = no CR.

## `&F197`: Cassette

Sources: TR 3.11.3 p.125–126, SH E7 p.103. Decimal defaults from the TR.

| Address | Name | Default | Content |
|---------|------|---------|---------|
| `&F197` | `SHORT HIGH` | 30 | High period of the 0 pulse |
| `&F198` | `SHORT LOW` | 23 | Low period of the 0 pulse |
| `&F199` | `LONG HIGH` | 79 | High period of the 1 pulse |
| `&F19A` | `LONG LOW` | 71 | Low period of the 1 pulse |
| `&F19B` (2) | `CHECK SUM` | | Checksum register |
| `&F19D` | `INFORMATION LEADER` | 80 | Header leader, no signal |
| `&F19E` | `INFORMATION TRAILER` | 20 | Header trailer, no signal |
| `&F19F` (2) | `INFORMATION SHORT 1` | 10000 | Header gap, first SHORT pulses |
| `&F1A1` | `INFORMATION LONG 1` | 40 | Header gap, first LONG pulses |
| `&F1A2` | `INFORMATION SHORT 2` | 40 | Header gap, second SHORT pulses |
| `&F1A3` (2) | `DATA SHORT 1` | 11000 | Data gap, first SHORT pulses |
| `&F1A5` | `DATA LONG 1` | 20 | Data gap, first LONG pulses |
| `&F1A6` | `DATA SHORT 2` | 20 | Data gap, second SHORT pulses |
| `&F1A7` | `DATA TRAILER` | 40 | Data block trailer, no signal |
| `&F1A8` | `RPOINT` | 22 | Threshold between SHORT and LONG |
| `&F1A9` | | | `b7` = use high-low transition `[SH]` |
| `&F1AA` (2) | | | Minimum leader 1 on receive `[SH]` |
| `&F1AD` | | | Value of port `&35` `[SH]` |
| `&F1AE` | | | `b7` = send data twice `[SH]` |
| `&F1AF` | | | Leader length 4 `[SH]` |
| `&F1B0` | | | Status. `b4` no ASCII file, `b3` write, `b2` end reached, `b1` first block, `b0` open `[SH]` |

## `&F1B2`: BASIC I

| Address | Content |
|---------|---------|
| `&F1B2` (2) | Processing pointer of ROM module commands |
| `&F1B5` (2) | AUTO line |
| `&F1B7` (2) | AUTO increment |
| `&F1BC` | Mode. `b7` set if `b3` of port `&1F` is set (normal). `b6` MODE 1. `b1` break off. `b0` error handler running |
| `&F1BD` | Slot in line search |
| `&F1BE` | Bank of the peripheral command found |
| `&F1BF` (2) | ROM bits for peripheral token table. `b7` of `&F1C0` = PC-1500 token table |
| `&F1C1` | Logical bank CURRENT |
| `&F1C2` | Logical bank SEARCH START |
| `&F1C3` | Logical bank SEARCH FOUND |
| `&F1C4` | Logical bank MERGED |
| `&F1C5` | Logical bank PREVIOUS I |
| `&F1C6` | Logical bank PREVIOUS II |
| `&F1C7` | Logical bank BREAK I |
| `&F1C8` | Logical bank BREAK II |
| `&F1C9` | Logical bank ERROR I |
| `&F1CA` | Logical bank ERROR II |
| `&F1CB` | Logical bank ON ERROR I |
| `&F1CC` | Logical bank ON ERROR II |
| `&F1CD` | Logical bank RESTORE |
| `&F1CE` | Logical bank INTERPRET |
| `&F1CF` (2) | BASIC interrupts, STOP or ON |
| `&F1D1` (2) | BASIC interrupts, ON |
| `&F1D3` (2) | BASIC interrupts, request stored |
| `&F1D5` | Slot selected by `TITLE`, `ADTBL` |
| `&F1D6`–`&F1DA` | `ADTBL+1` to `ADTBL+5`, see `memory.md` |
| `&F1DB`–`&F21C` | BASIC stack II |
| `&F21D`–`&F31C` | Input buffer, edit buffer in the TR. `[ROM]` `INIT` also keeps the first `&100` bytes of S0 here |

## `&F31D`: BASIC II

| Address | Content |
|---------|---------|
| `&F31D`–`&F32C` | Stack for interrupt masks |
| `&F32D`–`&F334` | Up to 8 active interrupts |
| `&F335` | Stack pointer for interrupt masks |
| `&F337`–`&F35E` | 5 bytes per active interrupt |
| `&F35F` (2) | Command token |
| `&F3BC` | `[ROM]` Next logical bank, used by `SSLOTMP` |
| `&F3BD`, `&F3BE` | `[ROM]` Pending part of S1 or S2 that joins S0 last: start high, `ADTBL` code. Used by `SSLOTMP` |
| `&F3BF` (2) | Last ROM bit, for reset |
| `&F3C1`–`&F3C3` | COM entry |
| `&F3C6` | Status display 2. `b7` KBII, `b3` S, `b1` CTRL, `b0` BATT |
| `&F3C7`–`&F4FF` | Default FCB |
| `&F3C8`–`&F446` | LIST buffer |
| `&F420`–`&F425` | `[ROM]` `INIT` work area in the default FCB: slot, slot flags, option, size, old S0 start (2) |
| `&F500`–`&F5FE` | Z80 stack |

## `&F600`: Display memory and fixed variables

| Address | Content |
|---------|---------|
| `&F600`–`&F64D` | PC-1500 LCD I |
| `&F64E` | Status display 0. `b7` DEF, `b6` I, `b5` II, `b4` III, `b3` SML, `b1` SHIFT, `b0` BUSY |
| `&F64F` | Status display 1. `b6` RUN, `b5` PRO, `b4` RESERVE, `b2` RAD, `b1` G, `b0` DE |
| `&F650`–`&F6FF` | `E$`–`O$`, 16 bytes each |
| `&F700`–`&F74F` | PC-1500 LCD II |
| `&F750`–`&F7FF` | `P$`–`Z$`, 16 bytes each |

## `&F800`: Block C

Addresses in pointers are in PC-1500 notation here.

| Address | Content |
|---------|---------|
| `&F800`–`&F84F` | LH-5803 stack |
| `&F860` | PC-1500 program module, start high, `b7` inverted |
| `&F861` (2P) | BASIC start |
| `&F863` | Memory start high, `b7` inverted |
| `&F864` | End of array variables high, `b7` inverted |
| `&F865` (2P) | S0 BASIC start |
| `&F867` (2P) | S0 BASIC end |
| `&F869` (2P) | MERGED start |
| `&F86B` | `MODEF` (TR p.116). `b7` RMT OFF, `b0` BEEP OFF, read by `BONOFF` |
| `&F871` | Wait. `&00` WAIT, `&02` WAIT x, `&03` WAIT 0, `&80` WAIT x,S |
| `&F872` (2P) | Wait operand |
| `&F875` | PRINT cursor x, GCURSOR x |
| `&F880` | Editor status. `b7` error lock, `b6` cursor on, `b5` result shown, `b4` list, `b3` RESERVE key string, `b2` blinking colon cursor, `b0` system message |
| `&F883` (2P) | Variable pointer for CALL |
| `&F885` | Variable length |
| `&F886` (2P) | Variable pointer for INPUT |
| `&F888` | Variable length |
| `&F88A` | Program status. `b7` stop/break, `b6` print, `b5` input, `b3` auto |
| `&F88C` | Argument counter for functions |
| `&F88D` | `&02` = TRON |
| `&F88E` | `&00` TROFF, `&FF` TRON, `&03` -trace |
| `&F88F` | Output buffer pointer (TR 6.3 p.201) |
| `&F890` | FOR stack pointer (TR 6.3 p.201) |
| `&F891` | GOSUB stack pointer (TR 6.3 p.201) |
| `&F892` | DATA stack pointer |
| `&F893` | Operator stack pointer |
| `&F894` | String buffer pointer (TR 6.3 p.201) |
| `&F895` | USING flags. `b7` `^`, `b5` `+`, `b4` `,` |
| `&F896` | USING integer part |
| `&F897` | USING string |
| `&F898` | USING decimal part + 1 |
| `&F899` (2P) | Array variables start, TR: pointer for variables |
| `&F89B` | Error code |
| `&F89C` (2P) | Current line. 0 in direct mode, confirmed on hardware. `[OBS]` Line 10 gives `&00`, `&0A` (emulator, original ROM) |
| `&F89E` (2P) | Current top |
| `&F8A0` (2P) | PREVIOUS address |
| `&F8A2` (2P) | PREVIOUS line |
| `&F8A4` (2P) | PREVIOUS top |
| `&F8A6` (2P) | SEARCH address |
| `&F8A8` (2P) | SEARCH line |
| `&F8AA` (2P) | SEARCH top |
| `&F8AC` (2P) | BREAK address |
| `&F8AE` (2P) | BREAK line |
| `&F8B0` (2P) | BREAK top |
| `&F8B2` (2P) | ERROR address |
| `&F8B4` (2P) | ERROR line |
| `&F8B6` (2P) | ERROR top |
| `&F8B8` (2P) | ON ERROR address. `b7` of `&F8B8` = ON ERROR GOTO 0 |
| `&F8BA` (2P) | ON ERROR line |
| `&F8BC` (2P) | ON ERROR top |
| `&F8BE` (2P) | READ pointer (DATA) |
| `&F8C0`–`&F8FF` | `A$`–`D$`, 16 bytes each |
| `&F900`–`&F9CF` | `A`–`Z`, 8 bytes each |
| `&F9D1` | `OPN DV`, peripheral device |

The addresses `&F89C`–`&F8BD` are confirmed by TR 6.3 p.201–202 with high byte first.

## `&F9E0`: Plotter II

The TR lists two different tables for this range, without saying which device each belongs
to (TR 6.3 p.203–204). `[RESOLVED]` The SH table differs again in part. The table below
follows the second TR table, which uses names that fit SH. The first TR table has other names and is
taken to belong to the CE-150 or an older state. See `iocs-printer.md`. `[ROM]` The CE-1600P ROM
uses the second table: `PCSIZE` keeps CSIZE in `&F9F5` `b3`–`b0` (`#4,&66FC`), `PROTATE` keeps
ROTATE in `&F9F4` `b7`–`b4` (`#4,&6A17`), `&F9EA` is a 16-bit value (`#4,&50B1`), and `b5` of
`&F9EE` is the key lock (`#4,&5081`). The first table puts CSIZE at `&F9F4` and the line type at
`&F9EA`.

| Address | Name | Content |
|---------|------|---------|
| `&F9E0` (2) | `ABSX` | Pen position X, 0.1 mm |
| `&F9E2` (2) | `OVRX` | X scissoring counter |
| `&F9E4` (2) | `OVRY` | Y scissoring counter |
| `&F9E6` (2) | `SZMY` | −Y scissoring limit |
| `&F9E8` (2) | `SZPY` | +Y scissoring limit |
| `&F9EA` (2) | `SRX` | Graph position X from `SORGN`, −4069 to 4069 |
| `&F9EC` (2) | `SRY` | Graph position Y |
| `&F9EE` | | Pen status `[SH]`. `b7` down, `b5` key lock, `b3` LLINE pen up, `b2` Y over, `b1` X over, `b0` lower pen |
| `&F9EF` | `MODE` | `b7` hardware initialized, `b6` pen change, `b5` printer not ready, `b1` roll paper, `b0` graphics. `[ROM]` `b5` is set by a low peripheral voltage, `SRA2` below `&A8` (`#4,&5777`) |
| `&F9F0` | | Hold counters, `b7`–`b4` Y, `b3`–`b0` X `[SH]` |
| `&F9F1` | | Motor phase, `b7`–`b4` X, `b3`–`b0` Y `[SH]` |
| `&F9F2` | | Value for port `&83` `[SH]` |
| `&F9F3` | | Pen motor, `b7`–`b4` hold, `b3`–`b0` phase `[SH]` |
| `&F9F4` | `CHR` | `b7`–`b4` ROTATE, `b3`–`b0` direction |
| `&F9F5` | `CSIZEP` | `b3`–`b0` CSIZE |
| `&F9F6` | `LINE` | `b3`–`b0` line type, `b7`–`b4` counter `[SH]` |
| `&F9F7` | `ZONE` | PZONE value |
| `&F9F8` | `PWORK` | See below |
| `&F9F9` | | Value of port `&35` `[SH]` |
| `&F9FF` | `LOCK` | `&00` LOCK, `&FF` UNLOCK |

`&F9F8` bits:

| Bit | TR 6.3 p.205 | SH E7 p.109 |
|-----|--------------|-------------|
| `b6` | No −Y scissoring in graphics mode on roll paper | Paper forward unrestricted |
| `b5` | Pen not moved at paper feed key | Same |
| `b3` | – | No hardware reset after power-off |
| `b2` | Fixed 0 | `&F9F9` kept |
| `b1` | Pen not lifted after LLINE/RLINE (type 20) | LLINE type 20 |
| `b0` | LLIST in special size | CSIZE kept |

## `&FA00`: BASIC registers and buffers

| Address | Content |
|---------|---------|
| `&FA00` | BASIC register `XX` |
| `&FA08` | `ZZ`. `[ROM]` `APO` writes its resume signature `&A5` to `&FA08`–`&FA0B`, see `system-startup.md` |
| `&FA10` | `YY` |
| `&FA18` | `UU` |
| `&FA20` | `VV` |
| `&FA28` | `WW` |
| `&FA30` | `SS` |
| `&FA38`–`&FAFF` | BASIC stack |
| `&FB00`–`&FB07` | Random number (TR 6.3 p.205) |
| `&FB10`–`&FB5F` | String buffer |
| `&FB60`–`&FBAF` | Output buffer (TR), cassette interface buffer (SH) |
| `&FB60`–`&FB8F` | Cassette header buffer |
| `&FB90` (2) | Start address |
| `&FB92` | Bank |
| `&FB93` (2) | End address |
| `&FB95` | Bank |
| `&FB96` (2) | Pointer to address/length block |
| `&FB98`–`&FBAF` | Address/length block: value for port `&31` (`b7` = last block), start, length |
| `&FBB0`–`&FBFF` | Input buffer (TR), BASIC tokenizer buffer (SH) |

Sources for block ranges: TR 6.1 p.196.

`[ROM]` The ROM also uses single bytes of `XX` and `ZZ` as scratch, with different widths per
routine. For example `(&FA05)` is a byte at `#3b,&721E` and a word at `#0,&2677`. So at least `&FA03`–`&FA09`
have no fixed meaning.

## `&FC00`: File work

See `iocs-files.md`.

| Address | Content |
|---------|---------|
| `&FC00` (2) | S1 RAM disk LOGFORM address |
| `&FC02` (2) | S1 FAT address |
| `&FC04` | S1 FAT checksum |
| `&FC05` | S1 media ID |
| `&FC06` | S1 base: 16 KB page of the header, `b7` = 1 not writable. `[ROM]` `#3a,&4F2F` |
| `&FC07` | S1 open file count |
| `&FC08`–`&FC0F` | S2, same layout |
| `&FC10` (2) | Byte count of the old sector |
| `&FC12` (2) | Number of new sectors |
| `&FC14` (2) | Byte count of the new sector |
| `&FC16` | Device name. `&01` X, `&02` Y, `&00` S1, `&01` S2 `[OCR?]`, `&04` COM, `&05` COM1, `&06` COM2 |
| `&FC17`–`&FC21` | Filename and extension |
| `&FC22` | Cluster counter in search |
| `&FC23` | First free cluster |
| `&FC24` (2) | Disk: buffer control address. RAM: dirblock address |
| `&FC27` | Dirblock number |
| `&FC28` (2) | Logical blocks per R/W |
| `&FC2A` (2) | Logical sector count, low |
| `&FC2C` (2) | Logical sector count, high |
| `&FC2E` (2) | Byte count, low |
| `&FC30` (2) | Byte count, high |
| `&FC32` (2) | Physical sector count |
| `&FC34` (2) | Remaining bytes |
| `&FC36` (2) | Current cluster |
| `&FC38` | Remaining sectors |
| `&FC39` (2) | Current R/W address |
| `&FC3B` | RAM disk error code |
| `&FC3C` (2) | Clusters so far |
| `&FC3E` (2) | FCB address |
| `&FC40` (2) | X/Y control address |
| `&FC42` (2) | LOGFORM address |
| `&FC44` (2) | FAT address |
| `&FC46` (2) | R/W FCB address |
| `&FC4B` | `&00` read, `&01` write, `&02` compare |
| `&FC4E` (2) | Current sector count of the file |
| `&FC50` | `b7` = new sector needed |
| `&FC51` | Disk full |
| `&FC52` | Sector done |
| `&FC56` | Value of port `&31` |
| `&FC57` | FAT write counter |
| `&FC58` | Device name for file search |
| `&FC5A` (2) | Current dirblock in file search |
| `&FC77`–`&FC88` | S2 format copied from the header, IDs from `&F9`. `[ROM]` `#3a,&4F9A` |
| `&FC89` | Sectors per track of that copy, not set by the mount. `[ROM]` `#3a,&4E07` |
| `&FC8A`–`&FC90` | S1 work area, previous values. `[ROM]` `#3a,&4F2D` |
| `&FC92`–`&FC98` | S2 work area, previous values. `[ROM]` `#3a,&4F2D` |
| `&FC9A`–`&FCA4` | NAME, new name |
| `&FCA5`–`&FCAF` | NAME, old name |
| `&FCB0`–`&FCCF` | For 16×8 matrix |
| `&FCD0` (2) | BASIC LINE x1 |
| `&FCD2` (2) | BASIC LINE y1 |
| `&FCD4` (2) | BASIC LINE x2 |
| `&FCD6` (2) | BASIC LINE y2 |
| `&FD00`–`&FDFF` | For Japan mode |

## `&FE00`: Interpreter work III

| Address | Content |
|---------|---------|
| `&FE00` (2) | CURRENT address, BASIC processing pointer |
| `&FE05` | Length of BASIC input |
| `&FE06` (2) | Last entered line number |
| `&FE0A` (2) | Error address for direct commands |
| `&FE0C` | `&01` = -trace |
| `&FE0D` | Logical bank error |
| `&FE10` | Left margin (columns − 1) |
| `&FE11` | Cursor position |
| `&FE12` | Max. cursor position (`&0D` position) |
| `&FE13` | Min. cursor position (behind the input prompt) |
| `&FE14` (2) | Start coordinates of the listed line |
| `&FE16` | End position y |
| `&FE18` | Characters to the right margin |
| `&FE19` (2) | Third line before the found line, high byte first |
| `&FE1B` | Logical bank |
| `&FE1C` (2) | Second line before |
| `&FE1E` | Logical bank |
| `&FE1F` (2) | Line before |
| `&FE21` | Logical bank |
| `&FE22`–`&FE31` | Universal |
| `&FE32` (2) | GCURSOR x |
| `&FE34` (2) | GCURSOR y |
| `&FE36`–`&FE39` | Parameter expression processing |
| `&FE3A` | FOR stack pointer II |
| `&FE3B` | GOSUB stack pointer II |
| `&FE3C` (2) | BASIC program selected by `TITLE`, start |
| `&FE3E` | Logical bank |
| `&FE3F` (2) | End |
| `&FE41` | Logical bank |
| `&FE42` | `b7` LLIST*, `b2` 2-line mode, `b0` first AUTO line |
| `&FE43` | `b6` ON.. |
| `&FE44` (2) | NEW base address |
| `&FE46` | `b2` CLS after direct command, `b1` Gcursor value in `&F875` |
| `&FE47`–`&FE55` | Variable processing |
| `&FE4C` | First letter of variable name |
| `&FE4D` | Second letter |
| `&FE50` (2) | DIM row index |
| `&FE52` (2) | Column index |
| `&FE56` (2) | Return address after INPUT, stack pointer save |
| `&FE5A` | Cursor y |
| `&FE5B` | Length of ERROR string |
| `&FE60` | Cursor x offset at INPUT (`&00`–`&19`) |
| `&FE61` | Value of port `&31` |
| `&FE63` | `b0` = line saved to `&FB10`–`&FBAB` |
| `&FE64` | RESTORE S0–S2 |
| `&FE65` | LPRINT COM, characters sent |
| `&FE66` | `[ROM]` LPRINT `TAB`: characters up to the TAB position, 0 for `TAB 0` (`#3b,&59C8`) |
| `&FE67` | `b0` = LPRINT, `b1` = `[ROM]` LPRINT `TAB` pending (`#3b,&59B8`) |
| `&FE68` | `b5` = INPUT string variable |
| `&FE69` | Number of the line saved to `&FB10`–`&FBAB` |
| `&FE6A` | Centronics PCONSOLE |
| `&FE6B` | PZONE |
| `&FE6D`–`&FE6F` | INIT string I |
| `&FE70`–`&FE72` | INIT string II |
| `&FE73` | Current tab position |
| `&FE74` | Table number, or bank of the table at `&FE75` OR `&80` |
| `&FE75` (2) | Table start |
| `&FE77` | `b7` XOFF sent, `b1` EOL CR+LF, `b0` EOL LF only, otherwise CR only |
| `&FE78` | `b7` = entry address valid |
| `&FE79` | `b1` no indent when listing long lines, `b0` send EOL at line overflow |
| `&FE7A` (2) | Jump address for BASIC commands |
| `&FE7C` (2) | Processing pointer for LPRINT |
| `&FF00`–`&FF1F` | `WAKE$(0)` |
| `&FF20`–`&FF3F` | `WAKE$(1)` |

## Corrected values from SH E7

The SH text has obvious typos in addresses. These are corrected above by their position in
the sorted list:

| SH text | Used here |
|---------|-----------|
| `F1b2` Pitch x | `&F182` |
| `F1CB` BREAK II, second occurrence | `&F1C8` |
| `F2BE` | `&F3BE` |
| `F665` | `&F865` |
| `F869` after `F888` | `&F889` |
| `F837` | `&F897` |
| `F808` | `&FB08` |
| `F800`–`FB4F` | `&F800`–`&F84F` (TR 6.1 p.197) |
| `F02b` end of S2 | `&F028` |
