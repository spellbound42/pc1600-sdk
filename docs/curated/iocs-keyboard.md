# Keyboard

Key routines, key matrix and key tables. Work area in `system-ram.md`. Key codes are listed in
TR 10.2 p.275.

## Data flow

The 1/64 s interrupt scans the keys, converts them with the key code table and stores the
codes in the 64-byte key buffer. `KEYGET` reads the buffer and converts the code with the
SHIFT, KBII or SHIFT-KBII table, depending on the status symbols (TR 3.2.5 p.38).

## Routines

From TR 3.2.1 p.30–36.

| Entry | Name | Input | Output | Affected |
|-------|------|-------|--------|----------|
| `&0166` | `KEYGET` | – | `CF` = 0: `A` = key code. `CF` = 1: `b4` of `&F07A` set (`ALARM$` while waiting), see `[RESOLVED]` below | `AF` |
| `&0169` | `KEYGETR` | – | As `KEYGET`, no wait. `CF` = 1: buffer empty | `AF` |
| `&0187` | `KEYGETND` | – | First code of the buffer, buffer unchanged. `CF` = 0: `A` = key code. `CF` = 1: buffer empty (TR p.35) | TR: none |
| `&016C` | `KBUFSET` | `DE` = data, `A` = count (1–63), 0 = clear | Clears the buffer, then loads it. Data within one bank | `DE` |
| `&016F` | `BREAKCHK` | – | `CF` = 1: BREAK pressed, buffer cleared | `AF` |
| `&018A` | `BREAKRESET` | – | Clear the BREAK latch and the key buffer | |
| `&0172` | `CURUDCHK` | – | `CF` = 1: cursor key. `A` `b7` / `b6` give which | `AF` |
| `&0175` | `KEYDIRECT` | – | `A` = key code now, `&00` = none. Buffer cleared | `AF` |
| `&0178` | `KEYSTRB` | `A` = strobe (0–8) | `A` = keys, 0 = pressed | `AF` |
| `&017B` | `KEYAUX` | `A` = `&00` main keyboard, `&02` RS-232C | `CF` = 1: parameter error | `AF` |
| `&017E` | `KEYSTATSET` | `A`, see below | – | – |
| `&0181` | `KEYSTATREAD` | – | `A`, see below | `AF` |
| `&0184` | `OFFCHK` | – | `CF` = 1: OFF pressed | `AF` |
| `&0217` | `KEYNORM` `[SH]` | – | Set the standard key tables | |

`[ROM]` `CURUDCHK`: `b7` = cursor down, `b6` = cursor up, as in SH B6 p.23. TR p.32 names the bits
by key symbol only. The routine reads strobe 7 `b7` for down and strobe 0 `b7` for up, and the key
code table gives `&0A` and `&0B` for these positions. With `KEYSTAT` 1 or 2 on, the bits come from
`&F07C`. With no cursor key pressed, a REPEAT code `&10` at the head of the key buffer is dropped.

`[RESOLVED]` `KEYGET` timeout. TR 3.2.1 p.31: `CF` = 1 is a timeout, no key within 10 minutes, with
`b4` of `&F07A` set. `[ROM]` `#6,&9296` sets the auto power-off counter `&F0AC` to `&04B0`
and `b2` of `&F07A` (KEYGET waits), then loops on the key buffer with `HALT` until `b4` of `&F07A` is
set. The interrupt counts `&F0AC` down every 0.5 s while `b2` is set and `b1` of `&F07B` is clear, and
calls the power-off `&0005` at 0 (`#3a,&424F`): after 10 minutes the computer turns off, after ON
`KEYGET` keeps waiting. `b4` is set only by the default `ALARM$` handler `#0,&0FC3` (alarm 2,
installed at reset `#0,&0C49`, also sets `b5` of `&F127`). So `CF` = 1 means: alarm 2 during the wait.
`[OBS]` Power-off after 600 s, the wait goes on after ON (emulator, original ROM).

`[SH]` `KEYAUX` `A` OR `&01` = sub-CPU as a further source (SH B6 p.23).

`[ROM]` `KEYAUX` (`#6,&941E`) clears `b0` and `b3` of `&F07B`, then: `b0` of `A` set selects the sub-CPU
(`#6,&A798` with `C` = `&16`, `b0` of `&F07B` set on success), else `b1` set selects RS-232C (`b3` of
`&F07B`), else the main keyboard. `CF` = 1 comes only from the sub-CPU path, there is no parameter
check. `[OBS]` The sub-CPU path returns `CF` = 1 (emulator, original ROM). `[OPEN]` The answer of the
sub-CPU on hardware.

With RS-232C selected, `KEYGET`, `KEYGETR` and `KEYDIRECT` read from the RS-232C.

`KEYSTATSET` and `KEYSTATREAD` values `[SH]` (SH B6 p.23):

| Bit | Function |
|-----|----------|
| `b4` | KEYSTAT 2, read only |
| `b3` | KEYSTAT 1, read only |
| `b2` | Repeat for all keys |
| `b1` | Repeat for most keys |
| `b0` | Key click |

Special keys are CTRL, SHIFT, SML, function keys, KBII, RCL, MODE, ON and OFF (TR p.34).

## BREAK key

`b1` of port `&1B` latches the BREAK key, 1 = pressed. `BREAKRESET` clears it (TR 3.2.3 p.38).
`[SH]` `b7` of port `&1F` shows the current state (SH B6 p.22).

The latch is set on the rising edge of `PB7`, IF register `&1B` (TR 7.9 p.234). `PB7` carries the
BREAK state from the sub-CPU, which debounces the key (SM 9-1 p.22, SM 9-3 p.27). The latch stays set
after the release, and a BREAK still held during `BREAKRESET` does not set it again.

`[ROM]` `BREAKCHK` keeps the latch. `BREAKRESET` also clears `b0` of `&F07C` (OFF flag) and waits
about 20 ms. `KEYDIRECT` returns `&0E` for BREAK alone, entry 0 of the key code table, not listed in
TR 10.2. BREAK together with a matrix key, or two keys in one row, gives `&00`.

`[ROM]` BREAK alone goes into the key buffer as `&0E`, like any other key. `KEYGET` returns it
unchanged when neither SHIFT nor KBII is on. With SHIFT or KBII on, the conversion `#3a,&48A7` maps it
through the SHIFT, KBII or SHIFT-KBII table. With `b7` of `&F079` set nothing is converted.

## Key matrix `[SH]`

SH B6 p.22. Read bits in port `&37`, 0 = pressed. Strobes 0–7 use `&1C`/`&1E`, strobe 8 uses
`b6` of `&1D`/`&1F`.

| Strobe | `b7` | `b6` | `b5` | `b4` | `b3` | `b2` | `b1` | `b0` |
|--------|------|------|------|------|------|------|------|------|
| 8 | | | | | | BS | KBII | CTRL |
| 7 | Pf_U | B | T | `$` | G | 9 | 6 | 3 |
| 6 | SML | Z | Q | DEF | A | CL | MODE | Pf_R |
| 5 | SPACE | V | R | `#` | F | P | Pf_L | `=` |
| 4 | RCL | C | E | `"` | D | `/` | `*` | `+` |
| 3 | ENTER | `(` | I | `&` | K | O | L | `)` |
| 2 | 0 | M | U | `%` | J | 7 | 4 | 1 |
| 1 | D_Pf | X | W | `!` | S | OFF | `-` | `.` |
| 0 | Pf_O | N | Y | SHIFT | H | 8 | 5 | 2 |

To read a row, set the bit in the direction port `&1C` or `&1D` and write its complement to
`&1E` or `&1F`. Reset the direction bit afterwards. No key interrupt may occur meanwhile: use
`DI` or set `b0` of `&F079`.

`[ROM]` Strobe 2 `b4` is `%` (F5), unclear in the SH scan: the key code table at `#6,&94FB` gives
`&15` there.

`KEYSTRB` shifts strobe 8 one bit to the left. `b0` then holds the ON key (TR p.33, SH p.23).

## Key buffer

64 bytes at `&F0DF`–`&F11E`, FIFO. `&F080` is the read index, `&F07F` the write index. Equal
pointers mean empty, or full if `b7` of `&F07F` is set. Set `b3` of `&F07A` while accessing the
buffer (SH B6 p.22).

## Key tables

The tables are in ROM, pointers in RAM. Point to your own tables to change the layout. Each
table must lie within one bank (TR 3.2.6 p.39).

| Table | Function | Address | Bank |
|-------|----------|---------|------|
| Key code | Matrix to key code | `KEYCDA` `&F120` | `KEYCDB` `&F11F` |
| SHIFT | Key code to SHIFT code | `SFTCDA` `&F084` | `SFTCDB` `&F086` |
| KBII | Key code to KBII code | `KNCD1A` `&F087` | `KNCD1B` `&F089` |
| SHIFT-KBII | Key code to SHIFT-KBII code | `KNCD2A` `&F08A` | `KNCD2B` `&F08C` |

Source listings of the tables are in TR 3.2.6 p.40–44.

`[SH]` The key code table starts with the BRK key, then strobes 8 to 0, each from `b0` to `b7`.
The other tables use the code minus `&08` as index, from code `&08` (Pf_L) to `&5A` (Z)
(SH B6 p.24).
