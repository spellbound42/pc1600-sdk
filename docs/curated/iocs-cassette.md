# Cassette Tape

Cassette interface of the CE-1600P. Default values of the work area are in `system-ram.md`.

Mode 0 is the PC-1600 format, mode 1 is the PC-1500 format.

## Hardware `[SH]`

SH B12 p.42.

| Function | Port |
|----------|------|
| Remote relay on | `b4` of `&82` |
| Remote relay off | `b5` of `&82` |
| Interface on | `b7` of `&82` |
| Send | `b7` of `&18`, buzzer line |
| Receive | `b2` of `&1F` |

## Routines `[SH]`

`CALL #5,&6008`, number in `C`. `CF` = 1: error in `A`. SH B12 p.44.

| `A` | Error |
|-----|-------|
| `&00` | BRK key |
| `&01` | Checksum error |
| `&02` | Verify error |
| `&03` | Read error |

| No. | Name | Function |
|-----|------|----------|
| `&02` | `RMTON` | Relay on |
| `&03` | `RMTOFF` | Relay off |
| `&04` | `HEADERSND` | Send the header at `&FB60`–`&FB8F` |
| `&05` | `HEADERCV` | Load the header to `&F21D`–`&F24C` |
| `&06` | `DATASND` | Send data from the list at `&FB98` |
| `&07` | `DATARCV` | Load data from the list at `&FB98` |
| `&08` | `CVERIFY` | Compare data from the list at `&FB98` |

`[OCR?]` The SH prints `c06` for `CVERIFY`, `&08` is assumed.

List at `&FB98`, one entry per block:

| Offset | Content |
|--------|---------|
| `+0` | 16 × bank. `&80` = end |
| `+1` (2) | Start address |
| `+3` (2) | Length |

## Mode 0: logical format

From TR 3.11.1 p.117–120.

| File type | Layout |
|-----------|--------|
| BASIC, machine language, RESERVE | Leader (8 s), header, space (2 s), program data, space (4 s) |
| ASCII | Leader, header, space, then 256-byte ASCII blocks with 4 s spaces |
| Data | Leader, header, space, then for each item status, space, data, space |

ASCII blocks are 256 bytes, the end of file is `&1A`. The last block is padded.

### Header

48 bytes (TR p.118, SH B12 p.43).

| Offset | Content |
|--------|---------|
| `&00` | Mode 1 type, see below |
| `&01`–`&0D` | File name, left-justified, filled with `&20` |
| `&0E`–`&10` | Extension |
| `&11` | `&0D` |
| `&12`–`&13` | Data size, low 16 bits |
| `&14`–`&15` | Load address, machine language only |
| `&16`–`&17` | Execution address, `&FFFF` with `&1F` = `&FF`: none |
| `&18` | Mode 2 type, see below |
| `&19` | Month |
| `&1A` | Day, BCD |
| `&1B` | Hour, BCD |
| `&1C` | Minute, BCD |
| `&1D` | Data size, high 8 bits |
| `&1E` | Load bank, machine language only |
| `&1F` | Execution bank, machine language only |
| `&20`–`&2F` | `&00` |

Up to 16 characters in the name. With `CAS:` it is up to 8 + 3 characters.

`[OCR?]` The fields around `&12`–`&13` for data and ASCII files are hard to read in the scan
of TR p.118. The SH says the length field is not used for ASCII files.

| Mode 1 | Mode 2 | File type | Layout |
|--------|--------|-----------|--------|
| `&01` | `&00` | Machine language | Program |
| `&02` | `&01` | BASIC, intermediate code | Program |
| `&02` | `&02` | RESERVE, internal code | Program |
| `&04` | `&04` | BASIC, ASCII | ASCII |
| `&04` | `&04` | Data, ASCII | ASCII |
| `&08` | `&04` | Data, special format | Data |

### Status part of data files

5 bytes (TR p.120): `a` (2) = element size + 3, `b` = 1st dimension − 1, `c` = 2nd dimension − 1,
`d` = `&88` numeric, or number of bytes per string element.

| `a` | `b` | `c` | `d` | Type | Data bytes |
|-----|-----|-----|-----|------|------------|
| `&000B` | `&00` | `&00` | `&88` | Numeric | 8 |
| `&0013` | `&00` | `&00` | `&10` | String | 16 |
| `&00D3` | `&19` | `&00` | `&88` | `@(*)` | 208 |
| `&01A3` | `&19` | `&00` | `&10` | `@$(*)` | 416 |

`[OCR?]` TR p.120 reads `0008` or `000B` and `0003` or `00D3`. The values are taken from
size + 3.

## Mode 0: physical format

Bits are frequency modulated. Default pulse widths (TR p.120):

| Bit | High | Low |
|-----|------|-----|
| SHORT, 0 | 163 µs | 164 µs |
| LONG, 1 | 409 µs | 409 µs |

The widths are set in `&F197`–`&F19A`. Time in ms `[SH]` (SH B12 p.42):

| Address | Formula |
|---------|---------|
| `&F197` | (44 + 18 × X) / 3580 |
| `&F198` | (172 + 18 × X) / 3580 |
| `&F199` | (44 + 18 × X) / 3580 |
| `&F19A` | (187 + 18 × X) / 3580 |

A read pulse longer than `&F1A8` is LONG. `b7` of `&F1A9` selects the edge.

Byte order: start bit LONG, then `b7`–`b0`.

Header block (TR p.121): SHORT × 10000, LONG × 40, SHORT × 40, LONG × 1, 48-byte header,
checksum (2 bytes, high first), LONG × 1, space.

Data block: SHORT × 11000, LONG × 20, SHORT × 20, LONG × 1, data, checksum, LONG × 1, space.

The checksum is the low 16 bits of the count of LONG bits in the data, without the start bit
of each byte.

Double write: with `b0` of `&F1AE` set `[SH]`, each block is followed by SHORT × 256, the data
again, checksum and LONG × 1. The PC-1600 does not normally use it (TR p.121).

## Mode 1: PC-1500 format

From TR 3.11.2 p.122–124.

Leader (8.01 s), header, gap (260 ms, 1260 ms for data files), data.

| File mode | Type |
|-----------|------|
| `&00` | Machine language |
| `&01` | BASIC |
| `&02` | RESERVE |
| `&04` | Data |

Header fields are file name (`&00` filled), execution address, file mode, data size − 1 and
load address. Data blocks are 80 bytes each with a checksum, the low 2 bytes of the sum of all
bytes. The file ends with `&55`.

Status part as in mode 0. Data parts use the internal code format, see `basic.md`. The inverted
MSB of the string start address does not apply here.
