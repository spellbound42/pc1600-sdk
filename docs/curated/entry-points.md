# Entry Points

All fixed entry points of the Z80 ROM. The TR guarantees that its IOCS entry addresses do
not change with new interpreter versions (TR 3 p.12). Details are in the file of each topic.

The list follows the jump table in SH E8 p.115–122. The **TR** column gives the printed TR
page where the address appears, not whether the description is identical. `[SH]` means the address is in the SH only. Names follow the
TR where it has one.

Many routines of `&01D5`, `&01D8` and `&01DE` are called by IOCS number in `C`. These numbers
are in `iocs-timer-sound.md`, `iocs-serial.md` and `iocs-files.md`.

`XX` is the BASIC register at `&FA00`, see `basic.md`. Ranges that hold no listed entry:
`&0070`–`&00B8`, `&00BB`–`&00BE`, `&00C1`–`&00D6` and `&00D9` are RAM calls of the display,
print, key and COM routines `[SH]`.

| Entry | Name | Function | TR |
|-------|------|----------|----|
| `&0000` | `RESET` | `RST &00`, warm start | `[SH]` |
| `&0005` | `APO` | Auto power-off, see `system-startup.md` | `[SH]` |
| `&0008` | – | `RST &08`, jump to `&F0CE` | TR 5.13 p.186 |
| `&0015` | `EXROMCAL` | ROM bit call, bit pattern in `DE` | `[SH]` |
| `&0018` | `BANKJP` | `RST &18`, bank jump, see `memory.md` | `[SH]` |
| `&001B` | `JPHLA` | Jump to address `HL`, bank `A`, see `memory.md` | `[SH]` |
| `&0020` | `BANKCALL2` | `RST &20`, bank call, see `memory.md` | p.130 |
| `&0023` | `CHKMSG` | For CHECK messages | `[SH]` |
| `&0028` | – | `RST &28`, jump to `&F0D1` | TR 5.13 p.186 |
| `&002B` | `APOTST` | Test whether auto power-on is possible | `[SH]` |
| `&0030` | – | `RST &30`, jump to `&F0D4` | TR 5.13 p.186 |
| `&0035` | `POCLOS` | Close all open files and power off, see `system-startup.md` | `[SH]` |
| `&0038` | – | `RST &38`, jump to `&F0D7` | TR 5.13 p.186 |
| `&003B` | `SSLOTMP` | Set system addresses for memory and program modules. `[ROM]` Rebuilds them from the module content, see `memory.md` | `[SH]` |
| `&003E` | `SETPRSLOT` | Set system addresses `&F050`–`&F05B`. `[ROM]` Rebuilds them from the module content, see `memory.md` | `[SH]` |
| `&0041` | `WAKE$` | BASIC `WAKE$` | `[SH]` |
| `&0044` | `WAKE$=` | BASIC `WAKE$=` | `[SH]` |
| `&0047` | `CALL` | BASIC `CALL` | `[SH]` |
| `&004A` | `OUT` | BASIC `OUT` | `[SH]` |
| `&004D` | `POKE` | BASIC `POKE` | `[SH]` |
| `&0050` | `JAPAN` | Japan mode only | `[SH]` |
| `&0053` | `JAPAN` | Japan mode only | `[SH]` |
| `&0056` | `EXROMAWK` | RAM allocation for ROM bank 3, address `&6000` | `[SH]` |
| `&0059` | – | Unused | `[SH]` |
| `&005C` | `POWER` | BASIC `POWER` | `[SH]` |
| `&005F` | `USGCNT` | Convert number in `XX` to `&FA10`–`&FA37` with USING format | `[SH]` |
| `&0062` | `TOKLEN` | ASCII length of token `DE` to `A` | `[SH]` |
| `&0066` | `NMI` | Non-maskable interrupt, PC-1500 LCD emulation | `[SH]` |
| `&006D` | `SUSING2` | Set USING parameters | `[SH]` |
| `&00E5` | `BSPCTR` | Enable or disable the LCD | p.13, p.27 |
| `&00E8` | `SLOTST` | Header test, see `memory.md`. `[ROM]` | `[SH]` |
| `&00EB` | `PRTASTR` | Display string `(DE)` up to code `A`, normal matrix only | p.12, p.14 |
| `&00EE` | `PRTGSTR` | Graphic print string `(DE)` up to code `A` | p.13, p.23 |
| `&00F1` | `PRTBSTR` | Display string `(DE)` up to code `A` | `[SH]` |
| `&00F4` | `LOC` | BASIC `LOC` | `[SH]` |
| `&00F7` | `LOF` | BASIC `LOF` | `[SH]` |
| `&00FA` | `EOF` | BASIC `EOF` | `[SH]` |
| `&00FD` | `DSKF` | BASIC `DSKF` | `[SH]` |
| `&0100` | `PRTANK` | Display character `A` | p.12, p.14 |
| `&0103` | `PRTDBL` | Display double character `DE` | `[SH]` |
| `&0106` | `PRTASTR0` | Display string to `&00`, normal matrix only | `[SH]` |
| `&0109` | `SETANK` | Set character mode (SH: home and clear cursor) | p.13, p.19 |
| `&010C` | `DBLMATR` | Possibly 16×8 matrix | `[SH]` |
| `&010F` | `LWIDTH` | 26 or 40 character mode | `[SH]` |
| `&0112` | `CLS` | Clear the screen | p.13, p.27 |
| `&0115` | `CRSRSET` | Set the cursor position | p.12, p.15 |
| `&0118` | `CRSRPOS` | Read the cursor position | p.12, p.15 |
| `&011B` | `RVSCHR` | Reverse characters | p.13, p.19 |
| `&011E` | `CRSRSTAT` | Set the cursor type | p.12, p.15 |
| `&0121` | `LINE` | Draw a line | p.13, p.20 |
| `&0124` | `BOX` | Draw a box | p.13, p.25 |
| `&0127` | `DOTSET` | Set a dot | p.13, p.19 |
| `&012A` | `DOTREAD` | Read a dot | p.13, p.21 |
| `&012D` | `UPSCRL` | Scroll up | p.12, p.16 |
| `&0130` | `DWNSCRL` | Scroll down | p.12, p.16 |
| `&0133` | `CGMODE` | PC-1600 or PC-1500 character set | p.13, p.24 |
| `&0136` | `CGSET80` | Set character set for codes ≥ `&80` | `[SH]` |
| `&0139` | `SMBLREAD` | Read status symbols | p.13, p.17 |
| `&013C` | `SMBLSET` | Set status symbols | p.13, p.18 |
| `&013F` | `ERSSTR` | Display spaces | p.13, p.17 |
| `&0142` | `INS1LN` | Insert a line | p.12, p.16 |
| `&0145` | `ERS1LN` | Delete a line, not removed | p.12, p.17 |
| `&0148` | `GCRSRPOS` | Read graphics cursor | p.13, p.25 |
| `&014B` | `GCRSRSET` | Set graphics cursor | p.13, p.26 |
| `&014E` | `PRTGCHR` | Graphic print one character | p.13, p.21 |
| `&0151` | `PRTGSTR0` | Graphic print string to `&00` | `[SH]` |
| `&0154` | `PRTGPTN` | Graphic print 1×8 dots | p.13, p.23 |
| `&0157` | `CPY1500LCD` | PC-1500 LCD emulation copy | p.13, p.25 |
| `&015A` | `GPTNREAD` | Read 1×8 dots | p.13, p.24 |
| `&015D` | `SAVELCD` | Save a screen line to RAM | p.13, p.22 |
| `&0160` | `LOADLCD` | Load a screen line from RAM | p.13, p.27 |
| `&0163` | `PRTBSTR0` | Display string to `&00` | `[SH]` |
| `&0166` | `KEYGET` | Wait for a key | p.30, p.31 |
| `&0169` | `KEYGETR` | Inkey | p.30, p.31 |
| `&016C` | `KBUFSET` | Set the key buffer | p.30, p.31 |
| `&016F` | `BREAKCHK` | BREAK check | p.30, p.32 |
| `&0172` | `CURUDCHK` | Vertical cursor keys | p.30, p.32 |
| `&0175` | `KEYDIRECT` | Key currently pressed | p.30, p.33 |
| `&0178` | `KEYSTRB` | Read the key matrix | p.30, p.33 |
| `&017B` | `KEYAUX` | Set the input source | p.30, p.34 |
| `&017E` | `KEYSTATSET` | Click and repeat | p.30, p.34 |
| `&0181` | `KEYSTATREAD` | Read KEYSTAT | p.30, p.35 |
| `&0184` | `OFFCHK` | Check OFF key | p.30, p.35 |
| `&0187` | `KEYGETND` | Inkey, buffer unchanged | p.30, p.35 |
| `&018A` | `BREAKRESET` | Clear the key buffer | p.30, p.36 |
| `&018D` | `MEMORYCHK` | Test memory, see `memory.md` | p.130, p.131 |
| `&0190` | `BANKSET` | Select a bank | p.130, p.131 |
| `&0193` | `BANKREAD` | Read the selected bank | p.130, p.132 |
| `&0196` | `SLOT1MAP` | Map slot 1 | p.130, p.132 |
| `&0199` | `SLOT2MAP` | Map slot 2 | p.130, p.133 |
| `&019C` | `BANKJUMP` | Inter-bank jump | p.130, p.134 |
| `&019F` | `BANKCALL` | Inter-bank call | p.130, p.134 |
| `&01A2` | `RSLT150` | Result print on the CE-150 | `[SH]` |
| `&01A5` | `F0TOK1500` | Search PC-1500 token table for tokens `&F0`.. The SH prints `FOTOK1500` and `FO..`, read as digit zero | `[SH]` |
| `&01A8` | `TOK1500` | As before, other commands | `[SH]` |
| `&01AB` | `EXCOMM1500` | Subroutine for `&01AE` | `[SH]` |
| `&01AE` | `COMM1500` | PC-1500 commands, e.g. XCALL | `[SH]` |
| `&01B1` | `BANKCPY` | `OUT (&31),B` and `LDIR` | `[SH]` |
| `&01B4` | `BOUT` | Beep | p.114, p.115 |
| `&01B7` | `SOUT` | One beep | p.114, p.115 |
| `&01BA` | `SWAIT` | Wait | p.114, p.116 |
| `&01BD` | `BONOFF` | Beep on or off | p.114, p.116 |
| `&01C0` | `BON` | Beep on | `[SH]` |
| `&01C3` | `BUZON` | Buzzer on | `[SH]` |
| `&01C6` | `CALLH` | Activate the LH-5803 | p.187 |
| `&01C9` | `P(A)OFF` | For power off and auto power off | `[SH]` |
| `&01CC` | `INT150` | Interrupt routine for PC-1500 peripherals | `[SH]` |
| `&01CF` | `NMI` | NMI | `[SH]` |
| `&01D2` | `USCNVHL` | Convert number in `XX` with USING format, address to `HL` | `[SH]` |
| `&01D5` | `TIMER` | Timer IOCS, number in `C`, see `iocs-timer-sound.md` | p.104 |
| `&01D8` | `COM` | Serial IOCS, number in `C`, see `iocs-serial.md` | p.67 |
| `&01DB` | `JAPAN` | Japan mode only | `[SH]` |
| `&01DE` | `FILE` | File IOCS, see `iocs-files.md` | p.48 |
| `&01E1` | `WPCHK` | RAM disk `A`, `B` ≥ `&80` = write protected | `[SH]` |
| `&01E4` | `SETMDSKSIZ` | Set size `&F055`/`&F05B`. `[ROM]` User RAM part, see `memory.md` | `[SH]` |
| `&01E7` | `INITMDSK` | Initialize slot `A` as `F`. `[ROM]` `C` = 16 KB pages kept for user RAM, `CF` = 1 error, see `iocs-files.md` | `[SH]` |
| `&01EA` | `POFF` | For power off | `[SH]` |
| `&01ED` | `PAOFF` | For auto power off | `[SH]` |
| `&01F0` | `JAPAN` | Japan mode only | `[SH]` |
| `&01F3` | `^` | Power | p.144 |
| `&01F6` | `AND` | BASIC `AND` | p.144 |
| `&01F9` | `OR` | BASIC `OR` | p.144 |
| `&01FC` | `CMPNUM` | Numeric comparison | p.144 |
| `&01FF` | `CMPSTR` | String comparison | p.147 |
| `&0202` | `FUNC` | BASIC functions | p.143, p.145 |
| `&0205` | `&` | Hexadecimal numbers | `[SH]` |
| `&0208` | `CRSRVS` | Possibly invert cursor, in interrupt | `[SH]` |
| `&020B` | `CGNORM80` | Normal character set for codes ≥ `&80` | `[SH]` |
| `&020E` | `STATSYMGET` | Read status symbols | `[SH]` |
| `&0211` | `STATSYMSET` | Set status symbols | `[SH]` |
| `&0214` | `KEYSCAN` | Key scan in interrupt | `[SH]` |
| `&0217` | `KEYNORM` | Normal key table | `[SH]` |
| `&021A` | `+` | Add | p.144 |
| `&021D` | `-` | Subtract | p.144 |
| `&0220` | `*` | Multiply | p.144 |
| `&0223` | `/` | Divide | p.144 |
| `&0226` | `MOD` | BASIC `MOD` | `[SH]` |
| `&0229` | `\\` | Integer division | `[SH]` |
| `&022C` | – | Unused | `[SH]` |
| `&022F` | – | Unused | `[SH]` |
| `&0232` | – | Unused | `[SH]` |
| `&0235` | `BANKPEEK` | PEEK# `(HL)` | `[SH]` |
| `&0238` | `BANKPOKE` | POKE# `(HL)` | `[SH]` |
| `&023B` | `SYSRESET` | Total reset of system RAM | `[SH]` |
| `&023E` | `ASCBIN` | Integer ASCII `(HL)` to `DE` | `[SH]` |
| `&0241` | `BCBINS` | BCD `XX` to two's complement `DE` | p.148 |
| `&0244` | `GETRESULT` | Last result `XX` as string to `(DE)` | p.150 |
| `&0247` | `BCDBIN` | BCD `XX` to integer `DE` | p.148 |
| `&024A` | `BI2BCD` | Integer `DE` to `XX` (BCD) | p.149 |
| `&024D` | `SCONT` | Set CONT address | `[SH]` |
| `&0250` | `SCA` | For CA key | `[SH]` |
| `&0253` | `RESCA` | CA after reset | `[SH]` |
| `&0256` | `TOKENIZE` | Process BASIC buffer | `[SH]` |
| `&0259` | `ARRAYIND` | Calculate index address of an array variable | `[SH]` |
| `&025C` | `EOCHK2` | Test end of statement (CR, `:`, ELSE) | `[SH]` |
| `&025F` | `LINLIST` | Read line at `(HL)` with cursor address `BC` to input buffer | `[SH]` |
| `&0262` | `DATSKP` | Skip rest of line from pointer `HL` | `[SH]` |
| `&0265` | `EOCHK3` | Test end of statement | `[SH]` |
| `&0268` | `BUFCLR` | Clear input buffer, cursor position `&00` | `[SH]` |
| `&026B` | `EOCHK2` | Same as `&025C` | `[SH]` |
| `&026E` | `EOSCHK` | Test attribute of `&027D` for end code | p.154 |
| `&0271` | `SERROR` | Set error address | `[SH]` |
| `&0274` | `EXPRESS` | Numeric or string parameter to `XX` | p.150 |
| `&0277` | `EXPREX` | As `&0274`, also evaluates a sub-expression | p.151 |
| `&027A` | `ALLCLOSE` | Close all open files | `[SH]` |
| `&027D` | `GETCDI` | Read attribute `(HL)` to `B`, see below | p.153 |
| `&0280` | `BASTACKRES` | Reset BASIC stack | `[SH]` |
| `&0283` | `STRCNV` | Integer `HL` to string `(DE)` | p.149 |
| `&0286` | `SLIST` | Set LIST start | `[SH]` |
| `&0289` | `VARPAR` | Variable parameter `(HL)` to address `DE` | `[SH]` |
| `&028C` | `LINSRH` | Search line `DE` or next to `&F8A6`–`&F8A9` | p.155 |
| `&028F` | `AUTORUN` | For ARUN | `[SH]` |
| `&0292` | `VARNAME` | Variable name `(HL)` to code in `DE` | `[SH]` |
| `&0295` | `RUNSET` | Set system addresses for RUN | `[SH]` |
| `&0298` | `SUSING` | USING `(HL)` | p.151 |
| `&029B` | `CMPTOK` | Compare `DE` with `(HL)` | `[SH]` |
| `&029E` | – | Same as `&005F` | p.152 |
| `&02A1` | `VARLET` | Copy `XX` to a variable | `[SH]` |
| `&02A4` | `VARGET` | Copy variable `(HL)` to BASIC register `(DE)` | `[SH]` |
| `&02A7` | `VARPEEK` | PEEK logical address `(HL)` to `A` | `[SH]` |
| `&02AA` | `POPDAT` | Get data from BASIC stack to `(DE)` | `[SH]` |
| `&02AD` | `VARLET2` | Copy BASIC register `(HL)` to variable `(DE)` | `[SH]` |
| `&02B0` | `VARPOKE` | POKE logical address `(HL)`, `A` | `[SH]` |
| `&02B3` | `VARADR` | Address of variable `DE` to `HL` | `[SH]` |
| `&02B6` | `TOKSRH` | Token of command ASCII `(HL)` to `DE`, code to `C`, length to `A` | `[SH]` |
| `&02B9` | `TOK2ASC` | Token `DE` to ASCII `(HL)` | `[SH]` |
| `&02BC` | `COMMADR` | Token `DE` to jump address `HL`, bank value to `C`, code to `A` | `[SH]` |
| `&02BF` | `EXROMCOM` | As `&02BC`, ROM bit `&F1BF` only | `[SH]` |
| `&02C2` | `EXROMBANK` | Select bank of ROM module `C` | `[SH]` |
| `&02C5` | `LINSRH2` | Search line `BC` from address `DE` | `[SH]` |
| `&02C8` | `LINSRHREL` | Search line `BC` relative from `(&F89C)`, e.g. GOTO | `[SH]` |
| `&02CB` | `EXCOMMEXE` | Execute command token `(&F35F)` of a ROM module | `[SH]` |
| `&02CE` | `LABSCH` | Search label `(HL)`, length `BC`, in all slots | `[SH]` |
| `&02D1` | `LBSCH2` | As `&02CE`, only in the slot selected by TITLE | p.156 |
| `&02D4` | `TADCNV` | Select logical bank `C` | p.156 |
| `&02D7` | `LOGADR` | Logical address `DE` to physical `BC`, bank value to `A` | `[SH]` |
| `&02DA` | `LOGEND` | Logical address of BASIC program end to `DE` | `[SH]` |
| `&02DD` | `EXROM3WK` | Assign `DE` bytes to ROM module 3, for own use. See below | `[SH]` |
| `&02DF` | `EXROMWK` | Assign `DE` bytes RAM to ROM module `C`, see `memory.md` | `[SH]` |
| `&02E2` | `DIRCOMEXE` | Execute direct command token `DE`, pointer `HL` | `[SH]` |
| `&02E5` | `PRGEXE` | Execute program from `(&FE00)`, after call of `&02BC` | `[SH]` |
| `&02E8` | `INPUT1` | For INPUT | `[SH]` |
| `&02EB` | `INPUT1` | For PRINT | `[SH]` |
| `&02EE` | `NXTADR` | Start address of the line after `HL` to `HL`, logical bank to `A` | p.156 |
| `&02F1` | `PASWPTST` | Test password and write protection of the TITLE slot, `CF` set | `[SH]` |
| `&02F4` | `PRGADR` | Set BASIC start and end `&FE3C`–`&FE41` | `[SH]` |
| `&02F7` | `EXROMCOMC` | Search same token in another ROM module | `[SH]` |
| `&02FA` | `RAMODSET` | Set system addresses of RAM modules, `A` = MODE (`&00`, `&01`). `[ROM]` Memory part of `MODE`, see `memory.md` | `[SH]` |
| `&02FD` | `ALLOFF2` | Plotter motors off | `[SH]` |
| `&0300` | `LPRTASTR2` | LPRINT `B` × `(HL)` | `[SH]` |
| `&0303` | `BINBCD` | `DE` to BCD, BASIC register `(HL)`. `[ROM]` Unsigned, 0–65535 | `[SH]` |
| `&0306` | `EOF2` | For EOF | `[SH]` |
| `&0309` | `JAPAN` | Japan mode only | `[SH]` |
| `&030C` | `EDRESET` | Editor reset | `[SH]` |
| `&030F` | `PRTWAITK` | Print `(DE)` to `&0D` and wait for a key | `[SH]` |
| `&0312` | `BASPARES` | Set BASIC parameters after reset | `[SH]` |

Some ROM versions have four more jumps after `&0312`, used only by the reset routine
(SH E8 p.122).

## Notes

`GETCDI` `&027D` `[SH]`: attribute bits in `B` (SH E8 p.120).

| Bit | Meaning |
|-----|---------|
| `b0` | Single ASCII code in `A` |
| `b1` | BASIC token in `DE` |
| `b2` | Binary coded line number in `DE` |
| `b3` | Double ASCII in `DE` |
| `b4` | Insert character |

`[RESOLVED]` `EXROM3WK` `&02DD`: TR 6.2 p.199 passes the size in `A`, written as
`CALL &02DD,A`. SH E8 p.122 passes it in `DE`. `[ROM]` `DE` is right: `&02DD` sets `C` = 3 and runs into
`EXROMWK`, whose first instruction at `&1A9D` is `LD A,C`, so a value in `A` is lost.

`[DECIDED]` `RST &18`, `RST &08`, `RST &28`: the TR reserves these for SHARP (TR 5.13 p.186).
The SH documents their function. Both hold. The table gives the function as the ROM has it
(`&0008` `JP &F0CE`, `&0018` `BANKJP`, `&0028` `JP &F0D1`). The reservation stays: a program that
uses these RSTs or redirects `&F0CE` or `&F0D1` depends on this ROM version.

SH spells several names differently, which is taken as OCR or typing noise: `EKSSTR`
(`ERSSTR`), `SUUT` (`SOUT`), `PKTGSTRO` (`PRTGSTR0`), `INSILN` (`INS1LN`), `ERSILN` (`ERS1LN`),
`DOWNSCRL` (`DWNSCRL`), `CPY150OLCD` (`CPY1500LCD`).
