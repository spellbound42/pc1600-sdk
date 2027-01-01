# System Start-up, Interrupts, Sub-CPU

Reset, boot order, interrupt handling and the LH-5803. Bits of the interrupt ports are in
`ports.md`.

## Reset

Execution starts at `&0000`. Reset sequence `[SH]` (SH B2 p.11):

1. Disable interrupts, initialize the stack pointer, switch the screen off, wait for the BRK
   key.
2. Read the reset cause from the timer chip (`C` = `&15`, `CALL &01D5`). It is stored in
   `&FA1B`. `[ROM]` It is converted into the start cause first (`#0,&034B`), see
   `iocs-timer-sound.md`.
3. Reset the main system parameters, depending on the cause.
4. Detect connected devices (ROM bits), then `CALL &4002` for each device, see below.
5. Detect memory modules. If they changed, set `b7` of `&FA23`, which shows `NEW0?` later.
6. Test whether a power-on without reset is possible, see below.
7. Device reset or total reset (`CALL &4002`), timer and interface reset.

Power-on without reset requires all of the following (SH B2 p.11):

- Power-on after auto power-off or `POWER AOFF`.
- Devices and modules unchanged.
- All devices have good batteries (`CALL &4002`, `A` = `&02`).
- The routine at `&F0CB`/`&F0CC` returns `CF` = 0.

`[ROM]` Power-on without reset (`#0,&0553`): `APO` (`#0,&0B66`) saves ports `&30`, `&31`, `&35`, `&3C`,
`&3D` and `SP` (`&F0DA`) and writes `&A5` to `&FA08`–`&FA0B`. At power-on the reset tests this
signature (`#0,&07E6`), then requires `&FA21`–`&FA24` = `&00` and `CF` = 0 from the routine at `&F0CB`.
Then `&FA08` is cleared, ports and `SP` are restored and `APO` returns to its caller (`#0,&0BBD`).
Otherwise `&FA08` is cleared and the start goes on as usual. `[OBS]` Resume after ON, and no resume
with `CF` = 1 from `&F0CB` (emulator, original ROM). `[RESOLVED]` `&FA21`–`&FA24` are the CHECK flags, see
CHECK messages below. `APO` resumes only if no CHECK message is pending.

`[ROM]` `APO` returns at once while BREAK/ON is held (port `&1F` `b7`, `#0,&0B67`). `POCLOS`
(`#0,&101A`) returns at once with `b2` of `&F07B` set (OFF key disabled), otherwise it runs `ALLCLOSE`
and `POFF` and writes no signature: after ON the computer starts without resume. `[OBS]` Checked
(emulator, original ROM).

## Start cause

The start cause is passed in `A` to the application (TR 3.5.2 p.63). One bit is set. The SH
gives the same bits for the code at `&FA1B` (SH B2 p.11).

| Bit | Cause |
|-----|-------|
| `b0` | ALL RESET |
| `b1` | RESET |
| `b2` | RESET from the external bus |
| `b3` | Always 0 |
| `b4` | Power-on by the ON key |
| `b5` | Power-on from the external bus |
| `b6` | Power-on by the wakeup function |
| `b7` | Power-on by the CI signal of the SIO |

## Boot order

Order at power-on (TR 3.5.2 p.63):

1. Boot program on a file device, such as a memory file or floppy.
2. System software module.
3. Application entry pointer. BASIC starts this way.

`[SH]` In detail (SH B2 p.12): peripheral devices (`CALL &4002`, `A` = `&05`, if found
`A` = `&06`), then system software in EPROM, then system software in RAM, then the application
entry pointer.

Formats: file device boot sector in `iocs-files.md`, system software header in `memory.md`.

### Application entry pointer

| Address | Content |
|---------|---------|
| `&F0DC` | Bank (0–7) |
| `&F0DD` (2) | Address |

Set at reset and all reset to the BASIC interpreter (TR 3.5.2 p.63–64).

State on entry (TR 3.5.2 p.63–64):

- `SP` is in the reset state.
- `I` and interrupt mode 2 are set. Interrupts are disabled.
- `A` holds the start cause. Other registers and flags are uncertain.
- I/O ports are in the reset state.
- The LCD is cleared, the status symbols are kept.

### Auto power-off check

The application must provide a routine that returns `CF` = 0 if power-on from auto power-off
is allowed, `CF` = 1 if not. Its initialization stores the entry in this pointer
(TR 3.5.2 p.64):

| Address | Content |
|---------|---------|
| `&F0CB` | Bank (0–7) |
| `&F0CC` (2) | Address |

### BASIC after start `[SH]`

SH B2 p.12:

- Sets its system addresses, depending on the start cause.
- At total reset clears the internal memory and the program memory selected with
  `INIT "Sn:","M"`.
- Without CHECK message it searches the devices for `AUTORUN.BAS` through the jump at `&400E`,
  loads and starts it.
- If a program in memory starts with `ARUN`, it runs through `JP &028F`.
- Otherwise direct input starts at `JP &0253`.

### CHECK messages `[SH]`

If any bit in `&FA21`–`&FA24` is set, a CHECK message is shown. `JP &0023` shows it and waits
for the CL key (SH B2 p.12). `[ROM]` The reset clears them (`#0,&0397`). The message is built in
the key buffer `&FB10` (`#0,&0C9E`). This confirms the table and corrects the SH in two cells:
`&FA21` `b4` is M (SH: H) and `b7` is the letter O (SH: 0).

| Address | `b7` | `b6` | `b5` | `b4` | `b3` | `b2` | `b1` | `b0` |
|---------|------|------|------|------|------|------|------|------|
| `&FA21` | O | 6 | N | M | L | K | J | I |
| `&FA22` | V | U | T | S | R | Q | P | 8 |
| `&FA23` | NEW0? | 1 | 2 | 3 | 4 | 5 | 7 | 9 |
| `&FA24` | A | B | C | D | E | F | G | H |

At a `WAKE$` event, the string at `&FF00`–`&FF1F` or `&FF20`–`&FF3F` is read into the key
buffer and the direct input of BASIC is called.

## Peripheral ROM calls `[SH]`

Header layout in `memory.md`. Function codes of the reset jump `&4002`, in `A`:

| `A` | Function |
|-----|----------|
| `&00` | Total reset |
| `&01` | Device reset |
| `&02` | Battery test |
| `&05` | Search boot program |
| `&06` | Start boot program |
| `&07` | Device can deregister itself |

The codes come from separate remarks in SH B2 and are collected here.

Function codes of the interrupt jump `&4005`, in `A`: `&00` from peripheral interrupt `b1`,
`&01` 0.5 s interrupt, `&02` 1/64 s interrupt (SH B3 p.13–14).

## Interrupts

The PC-1600 uses Z80 interrupt mode 2. `I` holds the high byte and port `&39` the low byte of
the vector location. The vector is stored at the system reset routine entry address minus 2,
low byte first. The entry address of the reset routine is at `&0003`–`&0004`
(TR 3.4.1 p.59).

Requests are read from `&32` and masked by `&35`, see `ports.md`. The timer has its own mask
and request registers, see `iocs-timer-sound.md`.

### Handling

From TR 3.4.1 p.59.

| Cause | Handling |
|-------|----------|
| Communication port received data | Store in the buffer, send XON or XOFF if needed |
| PC-1600 peripheral | E.g. paper feed on the CE-1600P |
| PC-1500 peripheral | E.g. paper feed on the CE-150 |
| 1/64 s timer | Key scan, cursor blink |
| Sub-CPU | 0.5 s timer, wakeup, alarm1, alarm2 |

The 0.5 s timer does the low battery check, analog input check, CI signal check, auto
power-off and RS-232C time-out.

`[SH]` Further detail (SH B3 p.13–14):

- 1/64 s: key scan and cursor blink only if `&F0B6` has `b7` set. Then ROM interrupt 2 and user
  interrupt 2 if `&F0B7` has `b7` set.
- 0.5 s: ROM interrupt 1, user interrupt 1 if `&F0B5` has `b7` set, `ON ADIN` and `ON PHONE`,
  auto power-off counter `&F0AC`, timeout counter `&F156`.
- 1 s: key test for `KEYSTAT 1`.

The NMI (`CALL &0066`) gives the LH-5803 access to the display while the Z80 rests, for the
PC-1500 display emulation in `MODE 1`.

### User interrupts

Five interrupts can call a user routine (TR 3.4.1 p.59–60): 1/64 s, 0.5 s, alarm1, alarm2,
wakeup. Bank and address are stored in the work area, see `system-ram.md`. For the 1/64 s and
0.5 s timers also set `b7` of `&F0B7` and `&F0B5`.

`[ROM]` The ROM selects the bank of the routine itself and restores the banks afterwards: `#3a,&42D2` returns
at once if the bank byte is below `&C0` (`b7` and `b6` set = active), else it calls `JPHLA`, see `memory.md`.
So the routine may also lie in page 2, for example in RAM in slot 1 (bank 0), whatever bank the page shows when
the interrupt comes. It ends with `RET`. `[OBS]` Checked for the 1/64 s timer with a routine in slot 1, page 2 on
bank 0 and bank 6 (emulator, original ROM).

Interrupt work area: `&F05E`, `&F068`, `&F069`–`&F078`, `&F07A` (TR 3.4.2 p.61).

## RST commands

From TR 5.13 p.186.

| Command | Use |
|---------|-----|
| `RST &00` | System reset |
| `RST &08` | Reserved by SHARP |
| `RST &10` | Reserved by SHARP |
| `RST &18` | Reserved by SHARP, see `memory.md` |
| `RST &20` | IOCS inter-bank call |
| `RST &28` | Reserved by SHARP |
| `RST &30` | Open to the user, `JP &F0D4` |
| `RST &38` | Open to the user, `JP &F0D7` |

Each user RST has 3 bytes of work area for a `JP` instruction.

## Processors

From SM 2 p.2:

| CPU | Role | Type |
|-----|------|------|
| SC-7852 | Main CPU | CMOS, Z80 compatible, 3.58 MHz |
| LH-5803 | PC-1500 compatibility, see below | CMOS, 8 bit, 2.6 MHz |
| LU57813P | Sub-CPU, see below | CMOS, 4 bit, 307.2 kHz |

The SC-7852 also holds the memory control, the interrupt control and an LH-5810 compatible port,
as its internal registers `&10`–`&1F` and `&30`–`&3F`, see `ports.md` (TR 7.1.1 p.214).

`LD A,I` copies `IFF2` to the P/V flag. On an NMOS Z80, P/V reads 0 if an interrupt is accepted
during this instruction. CMOS Z80 parts do not have this fault. `[OPEN]` The sources do not say which
applies to the SC-7852.

## LH-5803

The LH-5803 provides the PC-1500 compatibility. Only one of the two CPUs runs at a time,
because they share the buses. See TR 5.14 p.187. Its memory view is in `memory.md`.

Calling an LH-5803 program `[SH]` (SH B4 p.15):

1. Set the parameters:

   | Address | Content |
   |---------|---------|
   | `&F002` | `&20` no parameters, `&30` pass registers |
   | `&F00C` (2) | Start address in LH-5803 notation |
   | `&F00E` | Bank, `&00` = RPV, `&01` = SPV |
   | `&F004` | STATUS(T) |
   | `&F005` | `A` |
   | `&F006` (2) | `X` = `HL` |
   | `&F008` (2) | `Y` = `DE` |
   | `&F00A` (2) | `U` = `BC` |
   | `&F00F` (2) | `IX` |
   | `&F011` (2) | `IY` |

2. `CALL &01C6` (`CALLH`). Control returns to the Z80 when the LH-5803 ends.

## Sub-CPU

The sub-CPU LU57813P handles timers, power control and the analog inputs. Z80 side protocol
(TR 7.1.5 p.223):

1. Wait until the `BUSY` signal of the UART is high.
2. Within 500 µs after a change of the 1/64 s signal, send the command through UART ports
   `DATA1`–`DATA8` and pulse `DSTB`.
3. The sub-CPU pulses `Z9` when finished. Commands with a return value place it on `R33`–`R20`.
4. Read the return data from port `&33`.

Use the IOCS `&01D5` for this, see `iocs-timer-sound.md`.
