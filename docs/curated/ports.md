# I/O Ports

I/O map of the Z80 (SC-7852). Port details that belong to one device are in the matching
`iocs-*.md` file. Bank switching is in `memory.md`.

Writing a wrong value to `&30`–`&3D` stops the PC-1600 from operating properly
(TR 7.1.1 p.214). One wait state is inserted automatically in the machine cycle.

## Overview

From TR 7.1.1 p.214.

| Ports | Use |
|-------|-----|
| `&00`–`&0F` | Use prohibited |
| `&10`–`&1F` | LH-5810/LH-5811 compatible port, inside the SC-7852 |
| `&20`–`&27` | TC8576F UART |
| `&28`–`&2F` | Slot 2 |
| `&30`–`&3F` | SC-7852 internal control registers |
| `&40`–`&4F` | System reserve |
| `&50`–`&5B` | LCD drivers HD61102 |
| `&5C`–`&5F` | System reserve |
| `&60`–`&6F` | Slot 2 |
| `&70`–`&77` | Not assigned in the TR. Second floppy `[SH]` |
| `&78`–`&7F` | CE-1600F |
| `&80`–`&83` | CE-1600P |
| `&84`–`&BF` | Reserved for future extension |

## `&10`–`&1F`: LH-5810 compatible port `[SH]`

Corresponds to the PC-1500 port chip at `#&FF00`–`#&FF0F` (SH E6 p.94). `w` = write,
`r` = read.

| Port | Dir | Function |
|------|-----|----------|
| `&14` | w | Divider reset |
| `&15` | r | U register, serial receive |
| `&16` | w | L register, serial output |
| `&17` | w | F register, modulation of the serial output |
| `&18` | | OPC register. `b7` = buzzer line (active 0), `b6` = buzzer on |
| `&19` | | G register, wait control, baud rate |
| `&1A` | w | MSK register, interrupt mask. `b3` = RD, `b2` = TD, `b1` = `PB7`, `b0` = `IRQ` |
| `&1A` | r | Requests `b7` = RD, `b6` = TD, `b5` = `PB7`, `b4` = `IRQ`. Mask as above in `b3`–`b0` |
| `&1B` | | IF register, interrupt flip-flops, `b3`–`b0` as `&1A` write |
| `&1C` | | DDA register, direction of port A. Set bit = output |
| `&1D` | | DDB register, direction of port B |
| `&1E` | | OPA register, keyboard strobe |
| `&1F` | | OPB register, see below |

`&1F` bits, confirmed by the SC-7852 pin table (TR 7.1.1 p.212):

| Bit | Function |
|-----|----------|
| `b7` | BREAK/ON key |
| `b6` | Key strobe 8 |
| `b5` | 1/64 s pulse |
| `b2` | Cassette receive |

`LD A,&01`, `OUT (&1B),A` triggers an immediate interrupt (SH B3 p.13).

## `&20`–`&27`: UART `[SH]`

TC8576F. `&24`–`&27` mirror `&20`–`&23` (incomplete decoding) (SH E6 p.95).

| Port | Dir | Function |
|------|-----|----------|
| `&20` | r/w | Serial input and output |
| `&21` | | Parallel output, used as command port for the timer |
| `&22` | w | Parameters such as baud rate, register address in port `&23` |
| `&22` | r | Status of the serial interface |
| `&23` | w | Command and register address |
| `&23` | r | Status of the parallel interface |

The Z80 sends commands to the sub-CPU through the parallel data lines of the UART
(TR 7.1.5 p.222). See `iocs-serial.md` and `iocs-timer-sound.md`.

## `&28`–`&2F`, `&60`–`&6F`: Slot 2

Slot 2 select signals on the bus (TR 7.1.1 p.212):

| Signal | Active when |
|--------|-------------|
| `KA2` | Write to `&28`–`&2F` |
| `KA1` | Read from `&28`–`&2F` |
| `KA0` | Access to `&60`–`&6F` |

`&28` is the vertical bank switch, see `memory.md`.

The community source names these signals `K2#`, `K1#`, `K0#` (MS p.1).

## `&30`–`&3F`: Control registers

From TR 7.1.1 p.214. The LH-5803 reaches these at `#&A030`–`#&A03F`. `IOR`/`IOW` are the TR
register names.

| Port | Read | Write | Function |
|------|------|-------|----------|
| `&30` | `IOR MOD` | `IOW MOD` | Not described in TR or SH |
| `&31` | `IOR MAP` | `IOW MAP` | Bank select, see `memory.md` |
| `&32` | `IOR INT` | `IOW PRI` | Read: interrupt request. Write: not described |
| `&33` | `IOR P` | `IOW CDF` | Read: sub-CPU return data (TR 7.1.5 p.223). Write: not described |
| `&34` | `IOR LHMSK` | `IOW LHMSK` | Interrupt mask for the LH-5803 `[SH]` |
| `&35` | `IOR ZMSK` | `IOW ZMSK` | Interrupt mask for the Z80 |
| `&36` | `IOR ADRS` | `IOW CL1` | Not described in TR or SH. `[ROM]` Write: interrupt acknowledge, see below |
| `&37` | `IOR KB` | `IOW CGC` | See below |
| `&38` | – | `IOW STP` | CPU switch `[SH]`, used in power-off |
| `&39` | – | `IOW VCT` | Low byte of the interrupt vector (TR 3.4.1 p.59). `[ROM]` `&21`, see below |
| `&3A` | – | `IOW KA` | Not used |
| `&3B` | – | `IOW KS` | Not used |
| `&3C` | – | `IOW SLT` | Slot mapping, see below |
| `&3D` | – | `IOW C/D` | ROM variant latch, see below |
| `&3E`–`&3F` | – | – | Unused |

`[OPEN]` `&30`, `&32` write, `&33` write and `&36` have no description in TR or SH. `&36` write: the bit
order of the acknowledge.

### `&32`, `&35`: Interrupt bits

`&35` is the mask, set bit = enabled. `&32` shows the requests with the same bit meaning
(TR 3.4.1 p.58).

| Bit | TR 3.4.1 p.58 | SH B3 p.13–14 |
|-----|---------------|---------------|
| `b0` | Communication port received data | Same |
| `b1` | PC-1600 peripheral device | Same |
| `b2` | PC-1500 peripheral device | Same |
| `b3` | LH5801 | LH-5803 returns control to the Z80 |
| `b4` | 1/64 s timer | Same |
| `b5` | Key input | Unused |
| `b6` | Sub-CPU | Timer |
| `b7` | Must always be 0 | – |

`[DECIDED]` `b5`: key input (TR) against unused (SH). This document follows the SH. `[ROM]` The
ROM never enables `b5`: the reset writes the mask `&5F` (`#0,&05E3`), all other writes of `&35` in
the PC-1600 ROM are `&00`, `&01`, `&08` or a saved mask with bits cleared. The handler does not
test `b5` either. The emulator has no source for `b5`. `[OPEN]` Whether the hardware raises `b5`
on a key.

`b3`: the TR names the LH5801, the installed CPU is the LH-5803. `b6`: the timer is part of the
sub-CPU, so the sources fit.

`[ROM]` Interrupt handling:

- The reset sets `I` = `&03` and `&39` = `&21`, IM 2 (`#0,&0381`). The vector at `&0321` points to
  the entry `&082C`.
- The handler takes `&32` AND `&35`. `b0` (SIO) is handled alone. For the other causes `&35` is
  set to `&01` and interrupts are enabled again, so only the SIO can interrupt the handler
  (`#3a,&4115`). `&35` is restored at the end.
- Acknowledge: the handler writes `&36` with one bit cleared, `&FB` after `b3` and `&EF` after
  `b4`. The reset writes `&00`. The bit order of `&36` is not certain. A request that is not
  acknowledged stays active, a handler that returns with `EI` is entered again at once.
- `b5` is not handled.

### `&37`

| Direction | Function |
|-----------|----------|
| Read | Keyboard matrix input (SH B6) |
| Write `b4` | Clock `CK0` of the LCD driver on. 0 at power-on, set by the power-on routine (TR 7.1.1 p.212) |
| Write `&11` | First step of power-off, see below |

The TR calls the write register "CGC register write".

Power-off sequence (TR 7.1.1 p.213): write `&11` to `&37`, then `OUT (&38),A`, then `HALT`.

### `&3C`: Slot mapping

Write only. `[SH]` The value is mirrored at `&F08D` (SH E6 p.95, SH E7).

| Bit | Function | Source |
|-----|----------|--------|
| `b6` | Address range of `LHS1`–`LHS3`, see below | TR 7.1.1 p.211 |
| `b5` | `SLOT2MAP` with `A` = `&01` | `[MS]` p.2 |
| `b4` | `SLOT2MAP` with `A` = `&02` | `[MS]` p.2 |
| `b2` | `SLOT1MAP` with `A` = `&01` | `[MS]` p.2 |

| Signal | `b6` = 0 | `b6` = 1 |
|--------|----------|----------|
| `LHS1` | `#0,&A800`–`&AFFF` | `#0,&B000`–`&B7FF` |
| `LHS2` | `#0,&B000`–`&B7FF` | `#0,&A800`–`&AFFF` |
| `LHS3` | `#0,&B800`–`&BFFF` | `#0,&A000`–`&A7FF` |

The TR prints `&A800`–`&FAFF` for `LHS2` with `b6` = 1, which is a misprint. `[MS]` p.1
gives `&A800`–`&AFFF`.

`[MS]` p.2: `b6` = 1 serves PC-1500 memory expansions of up to 8 KB such as the CE-155. Use
`SLOT1MAP` and `SLOT2MAP` instead of writing the port directly.

`[ROM]` `BANKCALL`:

- `SLOT2MAP` sets `b5` for `A` = `&01` and `b4` for `A` = `&02` (`#0,&0A6D`). `SLOT1MAP` sets `b2`
  for `A` ≠ `&00` (`#0,&0A4D`). Both write `&F08D` and the port with `&35` = `&00`, so no Z80
  interrupt occurs meanwhile.
- The reset writes `&00`, then `&1B`, `&1A` or `&5B` (`#0,&03CE`–`&03EE`). `b4` is set in all
  three. `b0`, `b1` and `b3` are unknown.

### `&3D`: ROM variant latch

Write only. A write latches the data bus at the rising edge of `C/D` (TR 7.1.1 p.212). The
latched `D2`–`D0` appear as `A14A`–`A16A`, and `A16A` splits the bank 3 ROM (TR 7.8 p.233).
`[SH]` The value is mirrored at `&F07D` (SH E6 p.95, SH B1 p.6).

| Bit | Function |
|-----|----------|
| `b2` | `A16A`, 1 = `#3a`, 0 = `#3b` `[SH]` |
| `b1` | Japan ROM at `#4,&8000`–`&BFFF` `[SH]` |

`[RESOLVED]` The TR line reads as `D2` = `A14A` if taken in order, while the SH gives `b2` for
the ROM split. `[ROM]` The SH is right: `FILE` writes `&04` for ROM `#3a` (`#0,&106C`).

See `memory.md`.

## `&50`–`&5F`: LCD `[SH]`

SH E6 p.95. I and II are the two HD61102 drivers. TR p.214 assigns `&50` to both, `&58` to
IC3 and `&5B` to IC2.

| Port | Dir | Function |
|------|-----|----------|
| `&50` | w | Command I+II |
| `&52` | w | Data I+II |
| `&54` | w | Command II |
| `&55` | r | Status II |
| `&56` | w | Data II |
| `&57` | r | Data II |
| `&58` | w | Command I |
| `&59` | r | Status I |
| `&5A` | w | Data I |
| `&5B` | r | Data I |

`[DECIDED]` SH E6 p.95 lists `&51` as unused, SH B5 p.16 as busy test for I+II. `&53` and
`&5C`–`&5F` are unused. See `iocs-display.md`. `[ROM]` The ROM never reads `&51`. Its busy test for
I+II (`#0,&0806`, also at `#3a,&42DA` and `#6,&817F`) reads `&59` and `&55` and waits until `b7` of
both is 0. This document follows SH E6: `&51` is not used, the busy test for I+II reads `&59` and
`&55` as the ROM does. `[OPEN]` Whether the hardware decodes `&51`.

## `&70`–`&7F`: Floppy disk `[SH]`

`&78`–`&7F` drive I, `&70`–`&77` drive II with the same layout (SH E6 p.96).

| Port | Dir | Function |
|------|-----|----------|
| `&78` | w | Command, `&40` = read, `&60` = write, `&A0` = format |
| `&78` | r | Status. `b7` = motor not up to speed, `b6` = not write protected, `b3` = disk in drive |
| `&79` | w | Sector |
| `&7A` | w | `b7` = motor on |
| `&7A` | r | Status. `b6` = disk changed, `b1` = ready, `b0` = error (inverted) |
| `&7B` | r/w | Data |

`&7C`–`&7F` are unused. See `iocs-disk.md`.

## `&80`–`&83`: CE-1600P `[SH]`

SH E6 p.96.

### Plotter

| Port | Dir | Function |
|------|-----|----------|
| `&80` | | Interrupt mask, see below |
| `&81` | w | Disk reset when `b0` = 0 |
| `&81` | r | Interrupt cause, bits as `&80`. `b7` = cassette receive line |
| `&82` | | `b7` = cassette interface on, `b5` = RMT OFF, `b4` = RMT ON, `b3`–`b0` = pen motor |
| `&83` | | `b7`–`b4` = Y motor, `b3`–`b0` = X motor |

`&80` bits: `b5` = head at left stop, `b4` = print switch, `b3` = disk, `b2` = reverse paper
feed key, `b1` = paper feed key, `b0` = colour change key.

### Centronics interface

| Port | Dir | Function |
|------|-----|----------|
| `&80` | | Interrupt mask, `b3` = disk |
| `&81` | w | Disk reset when `b0` = 0 |
| `&81` | r | `b3` = disk interrupt, `b0` = busy |
| `&82` | | Handshake lines, `b5` = EXPRM, `b4` = STROBE |
| `&83` | | Parallel data |
