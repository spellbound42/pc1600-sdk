# RS-232C and SIO

## Overview

The PC-1600 has two connectors but only one serial/parallel LSI, so RS-232C (`COM1:`) and SIO
(`COM2:`) cannot be used at the same time. The default at power-on is SIO (TR 3.6.1 p.65).

## Calling the serial IOCS

1. Set the IOCS number in `C`.
2. Set the channel in `D` if needed.
3. `CALL &01D8`.

| `D` | Channel |
|-----|---------|
| `&00` | `COM:`, the channel selected now |
| `&01` | `COM1:` |
| `&02` | `COM2:` |

## Routines

From TR 3.6.3 p.67–74. Affected: `AF`, `AF'`, plus registers named in the table.

| No. | Name | Function | Input | Output |
|-----|------|----------|-------|--------|
| `&00` | `CRESET` `[SH]` | Reset | `A` as `SINIT` | |
| `&01` | `CWCOM` | Set parameters | `HL` = parameters, `D` | |
| `&02` | `CRCOM` | Read parameters | `D` | `DE` = address of the parameters |
| `&03` | `CSNDA` | Send one byte | `A` | Error in `A` |
| `&04` | `CRCVA` | Receive one byte, wait for data | | `A`, `CF` = 1: error |
| `&05` | `CRCVERR` `[SH]` | Read and clear receive error | | `A`, as `CSNDA` |
| `&06` | `CWIDTH` `[SH]` | Set PCONSOLE line length | `A`, `D` `[ROM]` | |
| `&07` | `CRCV1` | Receive one byte, no wait | | `A`. `ZF` = 1: no data. `CF` = 1: error |
| `&08` | – `[ROM]` | Test for data, no wait. The byte stays for the next read | | `A` = `&01` data, `&00` none. `CF` = 1: error |
| `&09` | `CNUMRCV` `[SH]` | Bytes in the receive buffer | | `DE` |
| `&0A` | `CNUMFRE` `[SH]` | Free bytes in the buffer | | `DE` |
| `&0B` | `CSETEOL` `[SH]` | Set PCONSOLE EOL code | `A`, `D` `[ROM]` | |
| `&0C` | `CZONE` `[SH]` | Set PZONE (`&08`–`&FF`) | `A`, `D` `[ROM]` | |
| `&0D` | `CSNDEOL` `[SH]` | Send EOL of the selected channel | | `CF` = 1: error, `A` as `CSNDA` |
| `&0E` | `CSETHS` | RS and ER high in auto handshake. `[SH]` May send XON | | |
| `&0F` | `CRESHS` | RS and ER low in auto handshake | | |
| `&10` | `CWOUTS` | Set outgoing control signals | `D`, `E` | Also `DE` affected |
| `&11` | `CRCTRL` | Read control signals | `D` | `A` |
| `&12` | `CWDEV` | Select channel, KI and PO | `A` | |
| `&13` | `CRDEV` | Read channel, KI, PO | | `A` |
| `&14` | `CESND` | Enable send by signals | `D`, `E`, `B` = timeout | |
| `&15` | `CERCV` | Enable receive by signals | `D`, `E`, `B` = timeout | |
| `&16` | `CSBRK` | Send `B` break characters | `B` | `A` = `&00` ok, `&01` BREAK key. Also `BC` |
| `&17` | `CSRCVB` | Reserve receive buffer | `HL` = `&0000`, or `&0050`–`&3FFF` | `A` = `&00` ok |
| `&1B` | `CCLRSB` | Initialize send work area | | |
| `&1C` | `CCLRRB` | Clear receive buffer and error flags | | |
| `&1D` | `CREOL` `[SH]` | Read EOL code | | `A` |
| `&1E` | `CRZONE` `[SH]` | Read PZONE | | `A` |
| `&1F` | `CRWIDTH` `[SH]` | Read PCONSOLE line length | | `A` |

SH names `&07` `CRXD`, `&11` `CRINS`, `&12` `CSETDEV`.

`[RESOLVED]` `[ROM]` `CNUMRCV` is function `&09` (`#6,&A4B8`), SH B9 gives `&08` and lists no `&09`. Function `&08`
takes a byte, keeps it for the next read and reports it in `A`.

`[ROM]` `CRCVA` returns `ZF` = 1 with `CF` = 0 when the byte is `&1A`, as in SH B9 p.31 (`#6,&9FFA`).

`[RESOLVED]` `[ROM]` `CERCV` enables on high signals like `CESND`, as in TR p.73 and SH B9 p.32. TR p.67 gives low.
Both store the same mask and test the same condition: every used signal is high, in the sense of
`CRCTRL`. On COM2 both store only the timeout.

`[RESOLVED]` `[ROM]` `CWIDTH`, `CSETEOL` and `CZONE` take the channel in `D` like `CWCOM` (`#6,&A338`), SH
B9 names `A` only. `CRWIDTH`, `CREOL` and `CRZONE` read the selected channel (`#6,&A342`).

`[ROM]` EOL code of `CSETEOL` and `CREOL` (`#6,&9EEE`): `b0` 1 = LF, 0 = CR, `b1` 1 = a LF after it.
So `&00` CR, `&01` LF, `&02` CR LF. `&F13F` holds it, `b1`–`b0` COM1, `b3`–`b2` COM2. `CSETEOL` does
not mask `A`.

`[ROM]` `CRESET` (`#6,&9F13`): `A` = `&00` sets the defaults of both channels and selects COM2, `&01`
keeps the COM1 parameters and selects COM2, `&02` keeps everything.

`[ROM]` `CCLRSB` (`#6,&A495`) clears only the send flags `&F151` but `b3`. The receive buffer stays.

`CSRCVB` with `HL` = `&0000` reserves the 40-byte standard buffer. It clears the send and
receive buffers and the error flags.

### Parameters of `CWCOM`

| Address | Content |
|---------|---------|
| `HL` (2) | 76800 / baud rate |
| `HL+2` | See below |

| Bit | Function |
|-----|----------|
| `b7` | SIN/SOUT control |
| `b6` | XON/XOFF control |
| `b5` | Parity, 1 = even, 0 = odd |
| `b4` | Parity check on |
| `b3`, `b2` | Character length: `00` 5, `01` 6, `10` 7, `11` 8 bits |
| `b1` | 0 |
| `b0` | 1 = two stop bits, 0 = one |

`[OCR?]` The stop bit level is read from a damaged scan, the SH agrees (SH B9 p.31).

### Errors of `CSNDA` `[SH]`

`b7` = BREAK key, `b1` = timeout (SH B9 p.31). The TR confirms both errors without bit numbers.

`[ROM]` `b2` = receive buffer full (`#3a,&64B8`): a byte that would make the write pointer reach the
read pointer is lost. So the buffer holds its size minus 1. Errors are kept in `&F150`.

### Control signals

`CWOUTS`, `E` (TR p.70, SH p.32):

| Bit | Function |
|-----|----------|
| `b7` | 1 = use `b1`, `b0`. 0 = auto handshake |
| `b1` | RS, 0 = high, 1 = low |
| `b0` | ER, 0 = high, 1 = low |

`CRCTRL`, `A`, same format as `INSTAT`, 0 = high, 1 = low (TR p.71, TR 5.7 p.175):

| Bit | Signal |
|-----|--------|
| `b5` | CI |
| `b4` | DSR (DR) |
| `b3` | CD |
| `b2` | CTS (CS) |
| `b1` | RTS (RS) |
| `b0` | DTR (ER) |

`CESND`, `CERCV`, `E`: clear the bit of each signal to use. `B` = timeout in 0.5 s, 0 = no
limit (TR p.72–73).

| Bit | Signal |
|-----|--------|
| `b4` | DSR |
| `b3` | CD |
| `b2` | CTS |

### `CWDEV`, `CRDEV`

| Bit | Function |
|-----|----------|
| `b7` | `CRDEV` only: 1 = channel open |
| `b6` | 0 = COM1, 1 = COM2 |
| `b2` | PO |
| `b0` | KI |

Bit positions from SH B9 p.32, the TR shows the same order.

## BASIC behaviour

TR 3.6.1 p.65–66, TR 5.7 p.171–175.

- Timeouts in `SNDSTAT` and `RCVSTAT` are in 0.5 s units, 0 = no limit. Do not omit the first
  expression.
- Auto handshake: with 8 bytes or less free in the receive buffer, RS goes low. It goes high
  again when 8 bytes or less remain.
- An open `COMn:` device works in units of 256 bytes. A CR is always converted to CR+LF.
- With XON/XOFF enabled, many commands may send XON (`&11`) at the start. XOFF is `&13`.
- For `COM2:` use the same XON/XOFF setting on `COM1:` and `COM2:`.
- CI power-on: the CI signal must be high for more than 1 s.
- Load of outgoing signals: 3–7 kΩ.

Receive buffer size by speed:

| bps | Bytes |
|-----|-------|
| 4800–9600 | ≥ 80 |
| 19200 | ≥ 130 |
| 38400 | ≥ 1100 |

## UART access `[SH]`

SH B9 p.30.

Port `&22`:

- Write: parameters if `b7` and `b6` of port `&23` are set. Baud rate example:
  `OUT &23,&C0`, `OUT &22,low`, `OUT &23,&C1`, `OUT &22,high`.
- Read: status. `b2` COM1 ready, `b1` character received, `b0` COM2 ready.

Port `&23`:

- Write: `&B4` select COM1, `&B5` select COM2.
- Write handshake: `b5` RTS (inverted), `b3` SNDBRK, `b1` DTR (inverted).
- Read: `b4` COM1 selected, `b2` DSR, `b1` CD, `b0` CTS (inverted).

The CI input is read with `SRINP`, see `iocs-timer-sound.md`.
