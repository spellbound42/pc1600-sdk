# BASIC Interpreter

Interpreter interface, data formats and token codes. Work area in `system-ram.md`, entries in
`entry-points.md`. Handler addresses of the tokens vary between ROM versions and are not
listed.

## Program memory `[SH]`

BASIC manages 5 logical banks, see `memory.md` for the open questions about them
(SH C1 p.55).

To find the first BASIC cell of the program selected by `TITLE`:

1. Read the slot number (0–2) from `&F1D5`.
2. Read the BASIC start and its logical bank from the slot's addresses.
3. Physical bank: `OUT &31,PEEK (&F1D5 + log_bank) AND &70`.

| | S0 | S1 | S2 |
|---|----|----|----|
| BASIC start | `&F865` (PC-1500 notation) | `&F019` | `&F023` |
| Its logical bank | `&F02B` | `&F01B` | `&F025` |
| BASIC end | `&F867` (PC-1500 notation) | `&F01C` | `&F026` |
| Its logical bank | `&F02C` | `&F01E` | `&F028` |

`PRGADR` `&02F4` copies start, end and logical banks to `&FE3C`–`&FE41`.

## Program text

Each line has a line number, a line length and the program data, ending in CR. Reserved words
are stored as 2-byte intermediate codes, other data as ASCII (TR 4.2.4 p.152).

| Offset | Content |
|--------|---------|
| `+0` | Line number, high byte |
| `+1` | Line number, low byte |
| `+2` | Line length, data with CR |
| `+3` | Data |
| | `&0D` |

The code `&FF` follows the last line (TR p.153). `[SH]` A next line number of `&0000` marks the
end of the logical bank, select the next bank (SH C1 p.56).

Example from TR p.153, starting at `&C0C5`, for `10 PRINT A`, `20 END`:

```
C0C5  00 0A       line 10
C0C7  04          length
C0C8  F0 97       PRINT
C0CA  41          A
C0CB  0D          CR
C0CC  00 14       line 20
C0CE  03          length
C0CF  F1 8E       END
C0D1  0D          CR
C0D2  FF          end of program
```

Line numbers in the text have two formats (TR p.154). `GOTO 100`:

| Format | Bytes |
|--------|-------|
| ASCII | `F1 92 31 30 30` |
| Binary, normally used | `F1 92 1F 00 64 00` |

`&1F` is the header, then the number, then a dummy `&00`.

## RESERVE area `[SH]`

Between module header and program area, in S0 `&C008`–`&C0C4` (SH C1 p.56). `[ROM]` The offsets count from
the S0 start: S0+`&08` to S0+`&C4`, so the addresses move along if S0 starts in a slot. The empty state is
`&00` (`#3b,&42F1`, reached through `SYSRESET`). With `&FF` in all `&BD` bytes the characters on the
function keys show up with a long delay, seen on hardware.

| Address | Content |
|---------|---------|
| `&C008`–`&C021` | String I |
| `&C022`–`&C03B` | String II, ALARM$ |
| `&C03C`–`&C055` | String III |
| `&C056`–`&C0C4` | Function keys |

Each function key entry is the key number and its characters or tokens, codes ≥ `&20`. Key
numbers: F1–F6 I `&01`–`&06`, II `&11`–`&16`, III `&09`–`&0E`.

## Variables `[SH]`

Fixed variables are listed in `system-ram.md`. All others are stored below the ROM module work
areas and grow downward. Their start is in `&F899` (PC-1500 notation). Their end is a page
boundary, high byte in `&F864` with `b7` reset (SH C1 p.57).

| Offset | Content |
|--------|---------|
| `+0` | First letter |
| `+1` | Second letter. `b7` array, `b5` string |
| `+2`–`+3` | Distance from `+4` to the next variable |
| `+4` | Row index for arrays |
| `+5` | Column index for two-dimensional arrays |
| `+6` | Bytes per element, `&88` = numeric |
| `+7` | Data |

## Arithmetic registers

Each register has 8 bytes (TR 4.1.2 p.140).

| Register | Address |
|----------|---------|
| `X` | `&FA00`–`&FA07` |
| `Z` | `&FA08`–`&FA0F` |
| `Y` | `&FA10`–`&FA17` |
| `U` | `&FA18`–`&FA1F` |
| `V` | `&FA20`–`&FA27` |
| `W` | `&FA28`–`&FA2F` |
| `S` | `&FA30`–`&FA37` |

SH writes them `XX`, `ZZ`, `YY` and so on.

## Data formats

From TR 4.1.3 p.141–142.

### Decimal number

Range ±9.999999999 × 10^99.

| Offset | Content |
|--------|---------|
| `+0` | Exponent, two's complement |
| `+1` | Sign, `&00` plus, `&80` minus |
| `+2`–`+6` | Mantissa, BCD |
| `+7` | `&00` |

| Value | Bytes |
|-------|-------|
| 123 | `02 00 12 30 00 00 00 00` |
| −0.0123 | `FE 80 12 30 00 00 00 00` |

### Binary number

Range −32768 to 32767.

| Offset | Content |
|--------|---------|
| `+0`–`+3` | Don't care |
| `+4` | `&B2` |
| `+5` | High byte |
| `+6` | Low byte |
| `+7` | Don't care |

`[OCR?]` The examples on TR p.142 are hard to read, 123 is printed with `&82` at `+4`. The text
and SH C2 p.58 say `&B2`.

### String

| Offset | Content |
|--------|---------|
| `+0`–`+3` | Don't care |
| `+4` | `&D0` |
| `+5` | Start address high, `b7` inverted |
| `+6` | Start address low |
| `+7` | Length, `&01`–`&50` |

Example: `&D0`, `&7B`, `&10`, `&07` is a string of 7 characters at `&FB10`.

## Function calls

From TR 4.1.4 p.143–147. On return `CF` = 0: result in `X`. `CF` = 1: `A` = BASIC error code.
Affected: `HL`, `DE`, `BC`, `AF`, `AF'`.

`&F88C` holds the argument count.

| Kind | Arguments | Setup | Call |
|------|-----------|-------|------|
| Numeric, one variable | `X` (BCD) | `DE` = code, `&F88C` = 1 | `&0202` |
| Numeric, two variables | `X` = operand, `Y` | `&F88C` = 2 | Entry of the function |
| Relational | `X`, `Y` | `D` = `&80`, `E` = operator, `&F88C` = 2 | `&01FC` |
| `STR$` | `X` | `DE` = code, `&F88C` = 1, `&F894` = `&10` | `&0202` |
| `VAL`, `ASC`, `LEN` | `X` = string info, data in the string buffer | `DE` = code, `&F88C` = 1 | `&0202` |
| `LEFT$`, `RIGHT$` | See below | `DE` = code | `&0202` |
| `MID$` | See below | `DE` = `&F17B` | `&0202` |
| String relational | `X`, `Y` = string info | `D` = `&80`, `E` = operator | `&01FF` |

Two-variable entries:

| Function | Entry |
|----------|-------|
| `+` | `&021A` |
| `-` | `&021D` |
| `*` | `&0220` |
| `/` | `&0223` |
| `^` | `&01F3` |
| `AND` | `&01F6` |
| `OR` | `&01F9` |

Relational operators in `E`:

| Operator | `E` |
|----------|-----|
| `<>` | `&00` |
| `<` | `&01` |
| `>` | `&02` |
| `=` | `&04` |
| `<=` | `&05` (numeric only) |
| `>=` | `&06` (numeric only) |

True gives 1 in `X`, false gives 0.

`LEFT$`, `RIGHT$`:

1. Check 8 free bytes: `(&F890)` < `(&F891)` − 8.
2. Write the string info to `(&F890)+4` to `(&F890)+7`, the data to the string buffer.
3. Set `&F892` = `(&F890)` + 8.
4. Put the numeric argument in `X`, then call.

`MID$`: as above with 16 free bytes. Write the third argument to `(&F890)+8` to `(&F890)+15`,
set `&F892` = `(&F890)` + 16, the second argument in `X`.

The stack pointers above are low bytes in the page `&FA` `[SH]`.

## Text routines

From TR 4.2.1–4.2.4 p.148–157. `X` is the arithmetic register.

| Entry | Name | Input | Output | Affected |
|-------|------|-------|--------|----------|
| `&0247` | `BCDBIN` | `X`, 0–65535 | `CF` = 0: `DE`, `ZF` if 0. `CF` = 1: `A` = `&13` range, `&07` not BCD | `AF`, `BC`, `DE`, `HL` |
| `&0241` | `BCBINS` | `X`, −32768 to 32767 | As `BCDBIN` | All |
| `&024A` | `BI2BCD` | `DE` | `X`, see below | All |
| `&0283` | `HTOA` | `HL` = number, `DE` = target | `DE` = last character, `B` = count | `HL`, `DE`, `BC`, `IX`, `AF` |
| `&0244` | `BCDASC` | `HL` = BCD source, `DE` = target | String ending in `&00` | `AF`, `BC`, `DE`, `HL`, `IX`, `IY`, `AF'` |
| `&0274` | `EXPRESS` | `HL` = text | `CF` = 0: `X`. `CF` = 1: `A` | `AF`, `BC`, `DE`, `HL`, `IX`, `IY` |
| `&0277` | `EXPREX` | As `EXPRESS`, tolerates a missing left parenthesis | As `EXPRESS` | As `EXPRESS` |
| `&0298` | `SUSING` | `HL` = USING data | `CF` = 0: `HL` = last + 1 | `AF`, `HL` |
| `&029E` | `USGCNT` | `X` | `Y`–`S` = ASCII, `A` = count. `CF` = 1: error | `AF`, `AF'`, `BC` |
| `&027D` | `GETCD1` | `HL` = text | `B` = attribute, see `entry-points.md`. `HL` = next. `CF` = 1: end of text | `AF`, `B`, `DE`, `HL` |
| `&026E` | `EOSCHK` | `B` from `GETCD1`, `A` | `ZF` = 1: end of statement | All |
| `&0262` | `DATSKP` | `HL` | `HL` = end of line | `AF`, `HL` |
| `&028C` | `LINSRH` | `DE` = line | See below | `AF` |
| `&02EE` | `NXTADR` | `HL`, `A` = logical bank, `(&FE2A)` last line, `(&FE2C)` its bank | `CF` = 0: `HL`, `A`. `CF` = 1: not found | `AF`, `AF'`, `HL`, `DE` |
| `&02D4` | `TADCNV` | `C` = logical bank, `DE` | `CF` = 0: `A` = physical bank in `b6`–`b4`, `DE`. `CF` = 1: no bank | `AF` |
| `&02D1` | `LBSCH2` | `HL` = label, `BC` = length | See below | `AF`, `BC`, `DE`, `HL`, `AF'` |

`[ROM]` `BI2BCD` treats `DE` as unsigned, 0–65535. Exception: a caller at `&4000`–`&7FFF` in bank 4
with `DE` ≥ `&8000` gets the signed value `DE` − 65536 (`#0,&1027`).

`LINSRH` result: `CF` = 0 the line or the next greater was found. `SRLINE` `&F8A8`, `SRADR`
`&F8A6` (high byte first, `b7` inverted), `SRADRb` `&F1C3`. `CF` = 1: these hold the greatest
line.

`LBSCH2` result: `CF` = 0 `STLINE` `&F8A8`, `SRADR` `&F8A6`, `SRTOP` `&F8AA`. It switches banks,
the caller may have to switch back.

`[RESOLVED]` `TADCNV`: the TR returns the bank in `A`, SH E8 p.121 says it selects the bank.
`[ROM]` The TR is right. `#0,&1529` writes no port. It returns `A` from the table `&F1D5`+`C`,
masked to `b6`–`b4`, the page 2 field of port `&31`. `CF` = 1 if `DE` is outside `&8000`–`&BFFF`
or the table entry is `&00`. For `C` = 5, `DE` ≥ `&C000` is also accepted and gives `&F1DA`.

`[RESOLVED]` `USGCNT`: TR entry `&029E`, SH lists the routine at `&005F` and `&029E`. `[ROM]` Both
work. `&005F` is `RST &18` to `#3a,&409F` (`JP &7F20`). `&029E` is `RST &18` to `&005F`, one bank
jump more.

## Stacks `[SH]`

SH C2 p.59. The BASIC stack is at `&FA38`–`&FAFF`.

| Stack | Pointer | Size |
|-------|---------|------|
| FOR-NEXT | `&F890`, low byte in page `&FA` | 12 bytes per entry |
| Intermediate results | `&F892`, above the FOR entries | 8 bytes |
| GOSUB | `&F891`, grows down from `&FAFF` | 6 bytes |

FOR entry, high byte first: `+0` variable address, `+2` end value, `+4` step, `+6` loop start
address, `+8` line of the loop start, `+A` program start, `b15` inverted.

GOSUB entry: `+0` address after GOSUB, `+2` return line, `+4` program start, `b15` inverted.

Bank stack: `&F1DB`–`&F21C` holds the logical banks `&F1CE` and `&F1C1`, FOR upward and GOSUB
downward. Pointers `&FE3A` and `&FE3B` are offsets to `&F1DB`.

## BASIC interrupts `[SH]`

SH C3 p.60–61. The Z80 interrupt routine sets request bits when the BASIC interrupt is active
through `STOP` or `ON`.

| Address | Content |
|---------|---------|
| `&F1CF` (2) | Interrupt on or stopped |
| `&F1D1` (2) | Interrupt on |
| `&F1D3` (2) | Request bits |

First byte: `b7` ADIN, `b6` `WAKE$(0)`, `b2` COM2, `b1` COM1, `b0` PHONE. Second byte: `b7`
`ALARM$`, `b6` `TIME$`, `b5`–`b0` KEY 6–1.

After each command the masks are tested. A routine runs only if the bit is set in all three.
Code of each routine at `&F32D`–`&F334`: `&00` PHONE, `&01` COM1, `&02` COM2, `&07` ADIN,
`&08`–`&0D` KEY 1–6, `&0E` `TIME$`, `&FF` free. At `&F337`–`&F35E` each has 5 bytes: logical
bank, top, address.

## Token tables `[SH]`

SH C4 p.62–63. Tokens of ROM modules are found through the pointer at `&4013` or `&6013`. The
table starts `&0036` bytes after it. `&0000` means no own commands.

| Offset | Content |
|--------|---------|
| `+0` | Bank value for port `&31`. `&80` = search another table |
| `+1` (2) | Jump address |
| `+3` (2) | Token, `&0000` = end of table |
| `+5` | Command type |
| `+6` | Length of the name |
| `+7` | Name |

Command type for statements: `b6` usable with ON, `b5` RUN mode, `b4` RESERVE mode, `b3`
programmable, `b2` direct, `b0` PRO mode. For functions, operators and system variables: `b2`
variable parameter count, `b1`–`b0` parameter count.

## Direct commands and programs `[SH]`

SH C5 p.64. On ENTER the input buffer `&F21D`–`&F31C` is tokenized into the BASIC buffer
`&FBB0`–`&FBFF`. The token goes to `DE`, the processing address to `HL`, then `&02E2` runs the
command. A handler returns `HL` as the pointer. `CF` = 1 with `A` = error code is an error. For
direct commands `(HL)` must be `&0D`, otherwise a syntax error follows.

Program execution is the same as a loop, entered through `&02E5`.

## Token codes

From TR 4.2.5 p.157–160, 188 codes, transcribed from the page images and compared by script with
SH E5. The SH spelling `WDTH` for `WIDTH` is taken as a typo.

The high byte is `&E0` or above. The low byte gives the type (TR 4.1.1 p.138, SH C4 p.62):

| Low byte | Type |
|----------|------|
| `&50`–`&51` | Operators |
| `&52`–`&5F` | System variables |
| `&60`–`&7F` | Functions |
| `&80`–`&FF` | Statements |

| Code | Name | Code | Name | Code | Name | Code | Name |
|------|------|------|------|------|------|------|------|
| `&E381` | `PAPER` | `&F0B6` | `LF` | `&F187` | `CLEAR` | `&F26D` | `PEEK` |
| `&E680` | `CSIZE` | `&F0B7` | `LLINE` | `&F18A` | `XCALL` | `&F26E` | `PEEK#` |
| `&E681` | `GRAPH` | `&F0B8` | `LLIST` | `&F18B` | `DIM` | `&F271` | `EOF` |
| `&E682` | `GLCURSOR` | `&F0B9` | `LPRINT` | `&F18C` | `DEGREE` | `&F272` | `LOC` |
| `&E683` | `LCURSOR`, not in ROM | `&F0BA` | `RLINE` | `&F18D` | `DATA` | `&F273` | `LOF` |
| `&E684` | `SORGN` | `&F0BB` | `TAB` | `&F18E` | `END` | `&F274` | `DSKF` |
| `&E685` | `ROTATE` | `&F0BC` | `TEST` | `&F192` | `GOTO` | `&F280` | `ADIN` |
| `&E686` | `TEXT` | `&F150` | `AND` | `&F194` | `GOSUB` | `&F282` | `CALL` |
| `&E7A9` | `RMT` | `&F151` | `OR` | `&F196` | `IF` | `&F283` | `ELSE` |
| `&E857` | `DEV$` | `&F158` | `MEM` | `&F198` | `LET` | `&F284` | `KBUFF$` |
| `&E858` | `COM$` | `&F15B` | `TIME` | `&F199` | `RETURN` | `&F285` | `KEY` |
| `&E859` | `INSTAT` | `&F15C` | `INKEY$` | `&F19A` | `NEXT` | `&F286` | `KEYSTAT` |
| `&E85A` | `RINKEY$` | `&F15D` | `PI` | `&F19B` | `NEW` | `&F287` | `KILL` |
| `&E880` | `OUTSTAT` | `&F160` | `ASC` | `&F19C` | `ON` | `&F288` | `MAXFILES` |
| `&E882` | `SETCOM` | `&F161` | `STR$` | `&F19D` | `OPN` | `&F28A` | `OUT` |
| `&E883` | `TERMINAL` | `&F162` | `VAL` | `&F19E` | `OFF` | `&F28B` | `POWER` |
| `&E884` | `DTE` | `&F163` | `CHR$` | `&F1A0` | `XPOKE#` | `&F28C` | `POKE` |
| `&E885` | `TRANSMIT` | `&F164` | `LEN` | `&F1A1` | `XPOKE` | `&F28D` | `RESUME` |
| `&E886` | `SETDEV` | `&F165` | `DEG` | `&F1A2` | `PAUSE` | `&F28E` | `RETI` |
| `&F052` | `ERN` | `&F166` | `DMS` | `&F1A4` | `RUN` | `&F290` | `BLOAD` |
| `&F053` | `ERL` | `&F167` | `STATUS` | `&F1A5` | `FOR` | `&F291` | `BSAVE` |
| `&F061` | `SPACE$` | `&F168` | `POINT` | `&F1A6` | `READ` | `&F292` | `CLOSE` |
| `&F084` | `CURSOR` | `&F16B` | `SQR` | `&F1A7` | `RESTORE` | `&F293` | `COPY` |
| `&F085` | `USING` | `&F16D` | `NOT` | `&F1A8` | `RANDOM` | `&F294` | `INIT` |
| `&F087` | `WIDTH` | `&F16E` | `XPEEK#` | `&F1AA` | `RADIAN` | `&F295` | `LOAD` |
| `&F088` | `CLS` | `&F16F` | `XPEEK` | `&F1AB` | `REM` | `&F296` | `OPEN` |
| `&F089` | `CLOAD` | `&F170` | `ABS` | `&F1AC` | `STOP` | `&F297` | `NAME` |
| `&F08F` | `MERGE` | `&F171` | `INT` | `&F1AD` | `STEP` | `&F298` | `SET` |
| `&F090` | `LIST` | `&F172` | `RIGHT$` | `&F1AE` | `THEN` | `&F299` | `SAVE` |
| `&F091` | `INPUT` | `&F173` | `ASN` | `&F1AF` | `TRON` | `&F2A0` | `PHONE` |
| `&F093` | `GCURSOR` | `&F174` | `ACS` | `&F1B0` | `TROFF` | `&F2A1` | `SNDBRK` |
| `&F095` | `CSAVE` | `&F175` | `ATN` | `&F1B1` | `TO` | `&F2A2` | `SNDSTAT` |
| `&F097` | `PRINT` | `&F176` | `LN` | `&F1B3` | `WAIT` | `&F2A3` | `COM` |
| `&F098` | `FILES` | `&F177` | `LOG` | `&F1B4` | `ERROR` | `&F2A4` | `RCVSTAT` |
| `&F099` | `LINE` | `&F178` | `EXP` | `&F1B5` | `LOCK` | `&F2B1` | `PCONSOLE` |
| `&F09A` | `PRESET` | `&F179` | `SGN` | `&F1B6` | `UNLOCK` | `&F2B3` | `MODE` |
| `&F09B` | `PSET` | `&F17A` | `LEFT$` | `&F250` | `MOD` | `&F2B4` | `PZONE` |
| `&F09F` | `GPRINT` | `&F17B` | `MID$` | `&F251` | `XOR` | `&F2B5` | `RENUM` |
| `&F0A0` | `LFILES` | `&F17C` | `RND` | `&F256` | `RXD$` | `&F2B6` | `AUTO` |
| `&F0A4` | `PITCH` | `&F17D` | `SIN` | `&F257` | `DATE$` | `&F2B7` | `ERASE` |
| `&F0A5` | `LCURSOR` | `&F17E` | `COS` | `&F258` | `TIME$` | `&F2B8` | `PASS` |
| `&F0B0` | `FEED` | `&F17F` | `TAN` | `&F25A` | `AIN` | `&F2B9` | `DELETE` |
| `&F0B1` | `CONSOLE` | `&F180` | `AREAD` | `&F25C` | `ALARM$` | `&F2BA` | `TITLE` |
| `&F0B2` | `CHAIN` | `&F181` | `ARUN` | `&F261` | `WAKE$` | `&F2BC` | `AOFF` |
| `&F0B3` | `BREAK` | `&F182` | `BEEP` | `&F265` | `HEX$` | `&F2BD` | `AS` |
| `&F0B4` | `ZONE` | `&F183` | `CONT` | `&F266` | `INP` | `&F2BE` | `OUTPUT` |
| `&F0B5` | `COLOR` | `&F186` | `GRAD` | `&F267` | `INSTR` | `&F2BF` | `APPEND` |

`[SH]` Further codes for Japan mode only (SH E5): `&F262` `ACNV$`, `&F263` `KCNV$`, `&F264`
`KN$`, `&F268` `JS$`, and `&F269`–`&F26C` as the K-string functions. Their names are unclear in
the text layer.

`[RESOLVED]` Differences from SH E5 p.89–93:

| Name | TR | SH |
|------|----|----|
| `EOF` | `&F271` | `&F221` |
| `LOF` | `&F273` | `&F223` |
| `GCURSOR` | `&F092` | `&F093` |
| `LCURSOR` | `&E683` and `&F0A5` | `&F0A5` |

`[ROM]` The keyword table in `#6` settles it (`#6,&B765` `GCURSOR`, `#6,&BAF0` `EOF`). `EOF`
`&F271` and `LOF` `&F273` follow the TR, `GCURSOR` `&F093` follows the SH, `&F092` is not used.
`LCURSOR` is only `&F0A5`. The table has no code `&E683`, the table above keeps it from the TR.
Entry layout: code (low byte first), attribute, name length, name, then 3 bytes.

The TR prints `RMT` as `PMT` and `KEYSTAT`, `MAXFILES`, `RCVSTAT` with a space.

Other codes in expressions (TR p.161):

| Symbol | Code |
|--------|------|
| `,` | `60 2C` |
| `AND` | `70 50` |
| `OR` | `70 51` |
| `<>` | `80 00` |
| `<` | `80 01` |
| `>` | `80 02` |
| `=` | `80 04` |
| `<=` | `80 05` |
| `>=` | `80 06` |
| `+` | `81 2B` |
| `-` | `81 2D` |
| `MOD` | `82 55` |
| `\` | `83 5C` |
| `*` | `84 2A` |
| `/` | `84 2F` |
| `+` sign | `85 2B` |
| `-` sign | `85 2D`, TR p.161 misprints `85 2B`, compare `#0,&2FDC` |
| `^` | `86 5E` |
| Square root | `F1 6B` |
| Function name | `FX XX` |
| `(` | `20 28` |
| Variable name | `40 XX`–`5A XX` |
| `)` | `10 29` |
| End of statement | `00 XX` |
