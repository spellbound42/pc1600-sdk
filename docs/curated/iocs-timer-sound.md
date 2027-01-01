# Timer, Analog Port, Beep

## Sub-CPU functions `[SH]`

SH B8 p.26: reset control of the Z80, interrupt control, real time functions, key click and
hour signal, password, A/D converter, battery test.

## Timer IOCS

`LD C,number`, `CALL &01D5` (TR 3.9 p.104).

| No. | Name | Function | Input | Output |
|-----|------|----------|-------|--------|
| `&00` | `SINIT` | Initialize timers and analog port | `A`, see below | |
| `&01` | `SBEEP` | Key click | | |
| `&02` | `SWRT` | Set calendar clock | `HL` = data | |
| `&03` | `SRRT` | Read calendar clock | `HL` = target | |
| `&04` | `SWWT` | Set wakeup timer | `HL` = data | |
| `&05` | `SRWT` | Read wakeup timer | `HL` = target | |
| `&06` | `SWA1T` | Set alarm1 timer, `ON TIME$` | `HL` = data | |
| `&07` | `SRA1T` | Read alarm1 timer | `HL` = target | |
| `&08` | `SWA2T` | Set alarm2 timer, `ALARM$` | `HL` = data | |
| `&09` | `SRA2T` | Read alarm2 timer | `HL` = target | |
| `&0A` | `SWPASS` `[SH]` | Set password | `DE` = 8 bytes | |
| `&0B` | `SPASSCHK` `[SH]` | Compare password, clear it if equal | `DE` = 8 bytes | `CF` = 1: different |
| `&10` | `SWMSK` | Set interrupt mask | `A` | |
| `&11` | `SRMSK` | Read interrupt mask | | `A` |
| `&12` | `SRIRQ` | Read interrupt cause | | `A` |
| `&13` | `SRINP` | Read CI signal | | `A` |
| `&14` | `SWPON` | Set power-on conditions | `A` | |
| `&15` | – `[SH]` | Read reset cause, see `system-startup.md` and below | | `A` |
| `&16` | `SKEYCHK` `[SH]` | KEYSTAT 1 possible | | `CF` = 0: yes |
| `&17` | `SKEYGET` `[SH]` | KEYSTAT 1 input | | `A` |
| `&18` | `SRA0` | Read main unit voltage | | `A` |
| `&19` | `SRA1` | Read analog input | | `A` |
| `&1A` | `SRA2` | Read peripheral voltage | | `A` |
| `&21` | `SRPON` | Read power-on conditions | | `A` |
| `&22` | `SWAB` | Set alarm beep | `A` | |
| `&23` | `SRAB` | Read alarm beep | | `A` |
| `&24` | `SWA1A` | Set analog trigger levels | `H` = upper, `L` = lower | |

Affected registers: `AF`. The clock and timer routines also change `HL`, `BC`
(TR 3.9 p.105–114).

### `SINIT`

| `A` | State |
|-----|-------|
| `&00` | ALL RESET |
| `&01` | Power-on after power-off by the OFF key |
| `&02` | Power-on after auto power-off |

### Date and time data

| Address | Upper 4 bits | Lower 4 bits |
|---------|--------------|--------------|
| `HL` | 0 | Month, `&0`–`&C` |
| `HL+1` | Day, tens (0–3) | Day, units |
| `HL+2` | Hour, tens (0–2) | Hour, units |
| `HL+3` | Minute, tens (0–6) | Minute, units |
| `HL+4` | Second, tens (0–6) | Second, units |

A nibble of `&F` keeps the old value on `SWRT`, and is not referenced on the timers. `[OBS]`
A whole field stays when one of its nibbles is `&F` (emulator, original ROM). `[OPEN]` Not checked on hardware. Timers
use `&00` at `HL+4`, and their read routines do not write `HL+4`. `SWRT` destroys the data at
`HL`–`HL+4`. `SWWT` disables the wakeup interrupt (TR 3.9 p.106–108).

### Interrupt bits

For `SWMSK`, `SRMSK`, `SRIRQ` (TR 3.9 p.109–110, SH B8 p.27):

| Function | TR | SH | ROM |
|----------|----|----|-----|
| Wakeup, `WAKE$(0)` | `b7` | `b7` | `b7` |
| Alarm1, `ON TIME$` | `b6` | `b6` | `b6` |
| Alarm2, `ALARM$` | `b5` | `b5` | `b5` |
| 1 s signal | `b2` | `b1` | not used |
| 0.5 s signal | `b1` | `b0` | `b1` |
| KEYSTAT 1 | | | `b0` |

`[RESOLVED]` `[ROM]` A set bit in `SWMSK` allows the interrupt, as in the SH. The TR says it masks it. `SWMSK`
keeps the mask in `&F12A`, and the interrupt handler processes only the `SRIRQ` bits set there.
`WAKE$`, `ON TIME$` and `ALARM$` set their bit to enable and clear it to disable.

`[RESOLVED]` `[ROM]` The 0.5 s signal is `b1`, as in the TR, the SH differs: its branch in the handler counts the auto power-off
(1200 × 0.5 s = 10 min) and the serial timeout. `b0` runs the KEYSTAT 1 handler. The handler does
not use `b2`, so the 1 s bit of the TR stays unconfirmed. The SH bits for 1 s and 0.5 s are wrong.
The default mask after ALL RESET is `&02`, each reset sets `b1` and `b0`.

`[OBS]` A timer with its bit set in the mask interrupts at its minute, with the bit clear it does
not (emulator, original ROM).

### Reset cause `&15`

`[ROM]` The value is the sub-CPU's code, not the start cause. The reset (`#0,&034B`) moves its bits
into the start cause of `&FA1B` in reverse order: `b7`–`b5` become `b1`–`b3`, `b3`–`b0` become
`b4`–`b7`, `b4` is dropped. Then a result with `b3` set (code `b5`) becomes `&01` (ALL RESET), and
0 becomes `&10` (ON key). `[OBS]` A new machine answers `&A0`, which gives `&01`, and `&FA1B`
holds `&4C` at run time, not `&01` (emulator, original ROM). `[RESOLVED]` `&FA1B` is part of the BASIC
register `UU` (`&FA18`–`&FA1F`) and of the output buffer `&FA10`–`&FA37` (`USGCNT`), so the start cause
is valid only until BASIC uses them. `[OBS]` `&01` after power-on, `&20` after `PRINT 1`, `T` after
`LIST` (emulator, original ROM).

### `SRINP`

`b5` of `A` = 1: CI signal low, 0: CI high (TR 3.9 p.111). `[SH]` `b2` = password set, `b1` =
analog input in range (SH B8 p.27).

### Power-on conditions

For `SWPON`, `SRPON` (TR 3.9 p.111). A set bit enables the function.

| Bit | Function |
|-----|----------|
| `b3` | Beep at every full hour while the power is on |
| `b2` | With `b1` set, beep each second from 7 s before the wakeup power-on |
| `b1` | Power-on by the wakeup timer. `SWMSK` `b7` must also be set |
| `b0` | Power-on by the CI signal. SH: `WAKE$(1)`. `[ROM]` `WAKE$(1)=` sets it, an empty string clears it (`#3a,&6DB1`) |

`b7`–`b4` are 0.

### Voltage values

| Routine | Value | Meaning |
|---------|-------|---------|
| `SRA0` | < `&AF` | Low battery |
| `SRA0` | > `&BE` | Low battery state released |
| `SRA2` | < `&A8` | CE-1600P battery low |

`[SH]` The A/D values vary strongly, read several times and average (SH B8 p.27).

### `SWAB`

| `A` | Beep on |
|-----|---------|
| `&00` | No alarm event |
| `&01` | Alarm1 only |
| `&02` | Alarm2 only |
| `&03` | Alarm1 or alarm2 |

`[ROM]` `b1` = alarm2 (`ALARM$`), `b0` = alarm1 (`ON TIME$`), as in the TR and the SH: `ALARM$`
sets `b1`. `SWAB` keeps the value in `b3`–`b2` of `&F12C`.

### Timer RAM `[SH]`

SH B8 p.28 shows how to copy part of the timer RAM. It depends on ROM addresses that vary
between versions, so it is out of scope here.

## Beep

From TR 3.10 p.114–116, entries `CALL`ed directly.

| Entry | Name | Input | Output |
|-------|------|-------|--------|
| `&01B4` | `BOUT` | `A` = tone, `BC` = duration, `DE` = count | `CF` = 1: stopped by BREAK |
| `&01B7` | `SOUT` | `A` = tone, `BC` = duration | As `BOUT` |
| `&01BA` | `SWAIT` | `BC` = time, wait `BC`/64 s | `CF` = 1: stopped by BREAK |
| `&01BD` | `BONOFF` | `b0` of `MODEF` `&F86B`, 1 = beep off, 0 = on. No register (TR p.116) | – |
| `&01C0` | `BON` `[SH]` | Beep on | |
| `&01C3` | `BUZON` `[SH]` | Buzzer on, beep stays | |

Tone range `&00`–`&FF`, duration `&0000`–`&FEFF`. `BOUT` ignores `BEEP ON/OFF`.

`[RESOLVED]` `BOUT` and `BEEP OFF`. TR 3.10 p.115: `BOUT` beeps regardless of `BEEP ON/OFF`. `[ROM]` Neither `BOUT` (`#3a,&5E96`) nor `SOUT` (`#3a,&5EB9`)
reads `MODEF`. `SOUT` toggles only `b7` of port `&18`. `BEEP OFF` is `b6` = 0 of port `&18`, which
`BONOFF` (`#3a,&5EFE`) sets from `b0` of `MODEF`, and which blocks the buzzer `[SH]`. So after
`BONOFF` with `BEEP OFF` both are silent, unless the caller sets `b6` itself. `[OBS]` `SOUT` and
sounds made by toggling `b7` directly are silent then and take the same time (hardware). `BOUT` was not tried.

`[ROM]` `BOUT` calls `SOUT` `DE` times, with `SWAIT` 6/64 s between the beeps. `DE` = 0 gives no
beep. `SWAIT` counts edges of `b5` of port `&1F`. All three test the BREAK latch (`b1` of port
`&1B`) and return with `CF` = 1 when it is set. `BON` (`#3a,&5F31`) clears `b0` of `MODEF`, then
runs `BUZON`. `BUZON` (`#3a,&5F39`) sets `b7` and `b6` of port `&18`, then runs `BONOFF`, so
`BEEP OFF` stays.

`[OBS]` `SOUT` takes `BC` / frequency within 5 %, `SWAIT` `BC`/64 s (emulator, original ROM).

- Frequency = 1300000 / (166 + 22 × `A`) Hz
- Duration = `BC` / frequency s

### Buzzer port `[SH]`

Port `&18`: toggle `b7` at the wanted frequency. `b6` = 0 blocks the buzzer. Keep interrupts
disabled during tone output (SH B7 p.25).
