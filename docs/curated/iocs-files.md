# Files

File API, FCB, file formats and the structure of the RAM disk (memory file). Floppy specific
parts are in `iocs-disk.md`.

## Calling the file IOCS

1. Set the parameters in the FCB and the registers.
2. Set the IOCS number in `C`.
3. `CALL &01DE`.

All registers are destroyed. `A` = `&00` on success, otherwise an error code (TR 3.3.2 p.48).

| Bit of `A` | Error |
|------------|-------|
| `b7` | Device does not exist |
| `b6` | Device could not be accessed |
| `b5` | No media in the device |
| `b4` | Routine not supported by the device |
| `b3` | Other |
| `b2` | No data left to read |
| `b1` | No free space on the media |
| `b0` | File not found, or directory full |

## Routines

`DE` = start of the FCB, except for `SET DMA` (TR 3.3.2 p.48–52).

| No. | Name | Function |
|-----|------|----------|
| `&0F` | `OPEN FILE` | Open the file named in the FCB |
| `&10` | `CLOSE FILE` | Close a file |
| `&11` | `SEARCH FIRST` | Find first file, copy its directory entry to the transfer address. Wildcards `?` and `*`, see [File names](#file-names). Not for COM, CAS |
| `&12` | `SEARCH NEXT` | Find next file as `SEARCH FIRST`. `A` = `&01` (`b0`) when no further file matches |
| `&13` | `DELETE FILE` | Delete, release data and directory entry. Wildcards. Not for COM, CAS |
| `&14` | `SEQUENTIAL RD` | Read one record (256 bytes) to the transfer address |
| `&15` | `SEQUENTIAL WR` | Write one record (256 bytes) from the transfer address |
| `&16` | `CREATE FILE` | Create a file. An existing file of that name is deleted first |
| `&17` | `RENAME FILE` | Rename `DE+&09`–`DE+&13` to `DE+&29`–`DE+&33`. Not for COM, CAS. Error if the new name exists |
| `&1A` | `SET DMA` | `DE` = transfer address |
| `&1B` | `GET ALLOC` | Device data, see below. Not for COM, CAS |
| `&1E` | `SET ATTRB` | Set attributes from `DE+&14` |
| `&23` | `GET LENGTH` | `[SH]` Logical block count of the file, `DE` high, `HL` low (SH B14 p.51) |

End of a search: BASIC `FILES` and `SET` call `SEARCH NEXT` until `A` = `&01` (ROM).
The TR only gives the general meaning of `b0`.

`[OBS]` `SEARCH FIRST` without any match ends the same way. On `S2` without a module the search gives
`&20`, no media (emulator, original ROM).

`CREATE FILE` writes the current time and date to the FCB. It writes `&00` to the file buffer
pointer, first cluster, file size, current record and current block.

`GET ALLOC` returns `E` = sectors per cluster, `BC` = sector size, `HL` = empty clusters. Free
bytes are `BC` × `E` × `HL`.

## File control block

57 bytes of FCB and 256 bytes of file buffer, 313 bytes in all (TR 3.3.1 p.46). The default
FCB is at `&F3C7`–`&F4FF`, used by `LOAD`, `SAVE`, `BLOAD`, `BSAVE`. Further FCBs are reserved
with `MAXFILES` and start at the address in `&F04E`, 313 bytes apart (SH B14 p.48).

| Offset | Name | Content |
|--------|------|---------|
| `+&00` | `FLNO` | File number from `OPEN`. `[SH]` `&00` = closed |
| `+&01` | `FDVNO` | Device name, 4 bytes, filled with `&00`. Must be set before an IOCS call |
| `+&05` | `FLMD` | Mode. `[SH]` `&01` input, `&02` output, `&03` append |
| `+&06` | `FBP` | File buffer pointer, length of valid data |
| `+&07` | `FBRP` | File buffer read pointer, offset in the buffer |
| `+&08` | `FSTATUS` | 1 = EOF detected on input |
| `+&09` | `FNAM` | File name, 8 bytes |
| `+&11` | `FEXT` | Extension, 3 bytes, filled with spaces |
| `+&14` | `FATT` | Attribute |
| `+&15` | | Reserved |
| `+&1F` | `FTIM` | Time, 2 bytes, see directory entry |
| `+&21` | `FDAT` | Date, 2 bytes, see directory entry |
| `+&23` | `FCLUS` | First cluster number, 2 bytes |
| `+&25` | `FSIZE` | File size in bytes, 4 bytes |
| `+&29` | `FFRE` | Device work area, 16 bytes |
| `+&30` | | Current record (`&00`–`&7F`) |
| `+&31` | | Current block, 128 records per block |
| `+&39` | | File buffer, 256 bytes |

`[SH]` Device names are `X`, `Y`, `S0`, `S1`, `COM`, `COM1`, `COM2`, `CAS` (SH B14 p.49). `S2`
is missing there, but it is used in the same chapter.

`[SH]` `+&09`–`+&28` hold the directory entry. Device work area in detail (SH B14 p.49):

| Offset | Content |
|--------|---------|
| `+&29` (2) | Current cluster in sequential access |
| `+&2B` (2) | Clusters already processed |
| `+&2D` | Cluster number in the FAT |
| `+&2E` (2) | Bytes per logical block, `&0100` |
| `+&30`–`+&32` | Logical block counter |
| `+&36` | `b0` FCB changed, `b1` file content changed |

`[RESOLVED]` The TR splits `+&30`–`+&31` into current record and block, the SH reads
`+&30`–`+&32` as one counter. With 128 records per block both may describe the same value.
`[ROM]` Both describe the same value: `+&30` `b6`–`b0` is the record in the block, `+&31`–`+&32`
the block, low byte first. The record number is block × 128 + record (`#3a,&59E2`, written at
`#3a,&564D`). `b7` of `+&30` is a flag, its meaning is not traced.

`[RESOLVED]` `#3a` and `#3b` show no write of a record size other than 256 to `+&2E`. Other write paths
are not excluded. `[ROM]` The only write found replaces size 0 by `&0100` (`#3a,&58E8`). Apart from
the same default in CE-1600F, no image (`#0`, `#3a`, `#3b`, `#6`, CE-1600P, CE-1600F) has an
indexed write to `+&2E`–`+&2F`. `[OBS]`
`MAXFILES` clears the FCB to `&00`. `OPEN` on the RAM disk sets `+&2E` to `&0100`, also over a
poked `&5A5A`, for output and for input (emulator, original ROM). The record size is always 256.

## File names

`[ROM]` The `FILE` routines take the FCB as it is. The RAM disk checks only the first byte of the
name: `&00` or a space gives error `&07`, `&E5` is stored as `&05` (`#3a,&5220`). It matches `?` as
any character (`#3a,&51F2`). It neither expands `*` nor checks characters or case, so a `*` in the
FCB is compared as a character.

`[ROM]` BASIC builds the FCB from a file descriptor `"DEV:NAME.EXT"` (`#3b,&77DC`–`&7A18`):

- Device (`#3b,&7930`): 1 to 4 characters before `:`, the first `A`–`Z`, the others `A`–`Z` or
  `0`–`9`. Otherwise error `&9B`, illegal drive name.
- Name and extension (`#3b,&795C`, `&79A5`, `&79E2`): `A`–`Z`, `0`–`9`, `` `@#$%^&()-_{}' `` and
  `&A6`–`&DF`. Two byte characters of the Japan mode are not covered here. Any other character,
  lower case and space included, gives error `&9D`. An empty name gives `&9D` as well.
- Length: characters beyond 8 of the name and beyond 3 of the extension are dropped without an
  error.
- Wildcards `?` and `*` are accepted only by the variant for `FILES` (`#3b,&789D`), the character
  table is 16 instead of 14 entries long. From the first `*` on, the rest of the field becomes `?`,
  characters after the `*` are lost (`#3b,&7903`). A `*` in the name without an extension gives
  the extension `???`. A `.` without an extension gives an empty extension. No name at all
  (`FILES "S2:"`) gives `????????.???`.

## File formats

Files other than ASCII start with a 16-byte header (TR 3.3.1 p.45, TR 5.5 p.167–168).

| Offset | Content |
|--------|---------|
| `+&00` | `&FF` = header present. Anything else = ASCII file, no header |
| `+&01` | `&10`, ID code |
| `+&02`–`+&03` | `&00`, reserved |
| `+&04` | Mode. `&10` machine language, `&21` BASIC in intermediate code |
| `+&05`–`+&07` | Data size, low, middle, high |
| `+&08`–`+&09` | Load address (machine language only) |
| `+&0A` | Load bank |
| `+&0B`–`+&0C` | Execution address, `&FFFF` = no autostart |
| `+&0D` | Execution bank, `&FF` = no autostart |
| `+&0E` | `&00`, reserved |
| `+&0F` | `&0F`, reserved |
| `+&10` | Data |

ASCII files use CR+LF between lines. `PRINT #n` writes `&1A` as end-of-file code on close.

## RAM disk

### Physical structure

A memory file uses 16 KB segments. Modules are divided into tracks of 4 KB, and tracks into
sectors of 512 bytes. All sectors have a serial logical sector number, so the file system
works like on the floppy (TR 3.3.3 p.53–54).

| | CE-161 | CE-1600M, CE-1620M |
|---|--------|--------------------|
| Tracks | 4 | 8 |
| Sectors per track | 8 | 8 |
| Bytes per sector | 512 | 512 |
| Sectors per FAT | 1 | 1 |
| FATs | 1 | 1 |
| Sectors per cluster | 1 | 1 |
| Files | 32 (28 with the data area of 28 clusters only) | 48 |
| Last logical sector | 31 | 63 |

Sectors 0–31 of a 32 KB module are in the first bank of the slot, 32–63 in the second bank.

### Logical structure

| Area | Content |
|------|---------|
| Boot sector | Logical sector 0, see below |
| FAT | File allocation table |
| Directory | 32 bytes per file |
| Data | Clusters |

### Boot sector

The header bytes `+0`–`+7` are also listed in `memory.md`. The module start holds this data
(TR 3.3.3 p.55). `[SH]` On the RAM disk the media ID data lie at `&8008`–`&801F`.

| Offset | Content |
|--------|---------|
| `&00` | `&55`, file module ID |
| `&01` | `&80` |
| `&02` | Checksum |
| `&03` | Boot flag, see `memory.md` |
| `&04`–`&05` | Jump address |
| `&06` | `&00` |
| `&07` | `[SH]` `&81` RAM, `&01` write protected |
| `&08` | Media ID |
| `&09`–`&0A` | Sector size |
| `&0B` | (Sector size / 32) − 1 |
| `&0C` | `DIRSFT` |
| `&0D` | Sectors per cluster − 1 |
| `&0E` | `CLSSFT` |
| `&0F`–`&10` | First logical sector of the FAT area |
| `&11` | `FATCNT` |
| `&12` | `MAXDIR` |
| `&13`–`&14` | First logical sector of the data area |
| `&15`–`&16` | `MAXCLS` |
| `&17` | `FATSIZ` |
| `&18`–`&19` | First logical sector of the directory area |
| `&1A` | Sectors per track |
| `&1B`, `&1C` | `&00` |
| `&1D`–`&1E` | Load address of the boot program |
| `&1F` | `&00` = load and execute, `&FF` = execute directly |
| `&20`–`&FF` | Boot loader |

Boot program start: disk at byte `&20`, RAM disk at the address in bytes `&04`–`&05`
(SH B14 p.47).

`[SH]` The checksum is the negated sum over `&8000`–`&801F` (SH B1 p.10).

### Format table

From TR 3.3.3 p.56. Common to all formats: sector size `&0200`, sector size/32−1 = `&0F`,
`DIRSFT` = `&04`, first FAT sector `&0001`, `FATSIZ` = `&01`, sectors per track `&08`.

| KB | ID | Clust−1 | `CLSSFT` | `FATCNT` | `MAXDIR` | Data | `MAXCLS` | Dir |
|----|----|---------|----------|----------|----------|------|----------|-----|
| 16 | `&F0` | `&00` | `&01` | 1 | `&20` | `&0004` | `&001D` | `&0002` |
| 32 | `&F1` | `&00` | `&01` | 1 | `&30` | `&0005` | `&003C` | `&0002` |
| 64 | `&F2` | `&00` | `&01` | 2 | `&30` | `&0006` | `&007B` | `&0003` |
| 96 | `&F3` | `&00` | `&01` | 2 | `&60` | `&0007` | `&00B8` | `&0003` |
| 128 | `&F4` | `&00` | `&01` | 2 | `&80` | `&000B` | `&00F6` | `&0003` |
| 160 | `&F5` | `&01` | `&02` | 2 | `&90` | `&000C` | `&009B` | `&0003` |
| 192 | `&F6` | `&01` | `&02` | 2 | `&90` | `&000C` | `&00BB` | `&0003` |
| 224 | `&F7` | `&01` | `&02` | 2 | `&F0` | `&0012` | `&00D8` | `&0003` |
| 256 | `&F8` | `&01` | `&02` | 2 | `&FE` | `&0014` | `&00F7` | `&0003` |
| 320 | `&F9` | `&03` | `&03` | 2 | `&D0` | `&0010` | `&009D` | `&0003` |
| 384 | `&FA` | `&03` | `&03` | 2 | `&D0` | `&0010` | `&00BD` | `&0003` |
| 512 | `&FB` | `&03` | `&03` | 2 | `&FE` | `&0014` | `&00FC` | `&0003` |
| 640 | `&FC` | `&07` | `&04` | 2 | `&D0` | `&0010` | `&009F` | `&0003` |
| 768 | `&FD` | `&07` | `&04` | 2 | `&D0` | `&0010` | `&00BF` | `&0003` |
| 896 | `&FE` | `&07` | `&04` | 2 | `&FE` | `&0018` | `&00DE` | `&0003` |
| 1024 | `&FF` | `&07` | `&04` | 2 | `&FE` | `&0018` | `&00FE` | `&0003` |

Allowed slots from the same table:

| KB | S1 ROM, RAM | S2 ROM | S2 RAM |
|----|-------------|--------|--------|
| 16, 32 | Yes | Yes | Yes |
| 64–256 | No | Yes | Yes |
| 320–1024 | No | Yes | No |

Sizes above 256 KB are listed for ROM modules in S2 only.

`[ROM]` `INIT` selects from the 16 KB to 256 KB rows only and ends with ERROR 103 on anything larger,
see [ROM behaviour](#rom-behaviour-rom). The other paths are not limited to these rows.

`[OBS]` RAM disks formatted with `SET ID` through `FILE` work in S2 above 256 KB (hardware, a 1 MB RAM
module with vertical banking). Formats 480, 512, 992 and 1024 KB were filled and read back
without a difference, 480 KB and 992 KB with 32 KB of user RAM in front (base page 2).

`CLSSFT` is log2(sectors per cluster) + 1. The SH describes it as log2 without the +1, which
does not fit the values (SH B14 p.48).

### FAT

The first byte holds the media ID. Then one byte per cluster, up to 254 clusters
(TR 3.3.3 p.56).

| Value | Meaning |
|-------|---------|
| `&00` | Cluster not used |
| `&01`–`&FE` | Used, value is the next cluster |
| `&FF` | Last cluster of the file |

### Directory

32 bytes per file (TR 3.8.3 p.96). The format of the floppy also applies to the RAM disk, as TR 3.3.3
p.56 refers to it.

| Offset | Content |
|--------|---------|
| `&00`–`&07` | File name, filled with spaces. `[SH]` First byte `&E5` = deleted |
| `&08`–`&0A` | Extension, filled with spaces |
| `&0B` | Attribute, see below |
| `&0C`–`&15` | `&00` |
| `&16`–`&17` | Update time |
| `&18`–`&19` | Update date |
| `&1A` | First cluster |
| `&1B` | `&00` |
| `&1C`–`&1F` | File size, low byte first |

Attribute: `b0` = read only. `[SH]` `b2` = not listed by `FILES`, `b5` = always set, usually
`&20`, `b1` = letter `I`, function unknown (SH B14 p.47).

Time and date are 16-bit values (TR 3.3.1 p.47, TR 3.8.3 p.96):

| Field | Bits |
|-------|------|
| Hour | `b15`–`b11` |
| Minute | `b10`–`b5` |
| Second / 2 | `b4`–`b0` |
| Year − 1980 | `b15`–`b9` |
| Month | `b8`–`b5` |
| Day | `b4`–`b0` |

The SH shows the seconds and the year as 0.

## RAM disk routines `[SH]`

`CALL #3,&4008`, number in `C`, slot in `A` (`&01` = S1, `&02` = S2) (SH B14 p.51). `DE` and
other registers as listed.

`[ROM]` This entry does not work as described, the usable path is `FILE` `&01DE`, see
[ROM behaviour](#rom-behaviour-rom).

| No. | Name | Function |
|-----|------|----------|
| `&80`–`&87` | | As for the floppy, see `iocs-disk.md` |
| `&88` | `SET ID` | Set media ID from `HL+&00`–`HL+&12`. Clears FAT, directory and sector 0 |
| `&89` | `SECTSET` | Select bank of logical sector `DE`, address to `HL'` |
| `&8A` | `LOGREAD` | Read `B` sectors of `&200` bytes to `(HL)`. `DE` = first logical sector |
| `&8B` | `LOGWRITE` | Write sectors, as `LOGREAD` |
| `&8C` | `GET DISKSIZ` | RAM disk size in 16 KB units to `C`. `[ROM]` Overwrites module bytes |
| `&8D` | `GET RAMSIZ` | RAM size in slot `A`. `D` = 16 KB units, `E` = rest in 4 KB units. `[ROM]` Overwrites module bytes |
| `&8E` | `SEARCH BOOT` | Search boot program. `CF` = 0: found, slot number in `&FC16`. `[ROM]` `CF` = 1: found (`#3a,&510F`). Searches S1, then S2, `A` is not used. Boots on header byte `+3` = `&C3` or `&18`, see `memory.md` |
| `&8F` | `START BOOT` | Start the boot program |
| `&90` | `SET DISKSIZ` | Set size in 2 KB units to `&F055` or `&F05B`. `[ROM]` This is the user RAM part, see `memory.md` |

Further entries: `WPCHK` `&01E1`, `SETMDSKSIZ` `&01E4`, `INITMDSK` `&01E7`, see
`entry-points.md`.

### ROM behaviour `[ROM]`

Addresses are in `#3a` unless stated otherwise.

Logical sector to memory (`SECTSET` `&4DA0`):

| Value | Calculation |
|-------|-------------|
| 16 KB page | Base page + sector / `&20` |
| Address | `&8000` + (sector MOD `&20`) × `&200` |

Port output for the page is in `memory.md`. The base page is at `&FC06` or `&FC0E`. Sectors `&0000`–
`&07FF` are in range, sector `&0800` and above wrap.

SH B14 p.51 gives the address in `HL'`, `&4DA0` returns it in `HL`. `#3,&4008` is not usable
for this. `[OBS]` Through `FILE` the address comes in `HL`: `C` = `&89`, `DE` = `&D201` returns
`HL` = `&8200` (emulator, original ROM).

Calling the routines `&80`–`&90`:

- `#3,&4008` jumps to the dispatcher `&49BE`, which starts with `POP AF`. That matches only the
  `PUSH AF` at `&49B2`. A direct call loses its return address and gets a wrong `A`. No ROM code uses
  this call.
- `CALL &01DE` works: number in `C`, slot in `A`, `DE` = address before a device name `S1` or `S2`,
  further registers as listed. The ROM does this for `&83`, `&87` and `&90` (`#0,&105C`).
- The name only routes the call, the slot comes from `A`. `FILE` sets `&FC16` and destroys `IY`.
- For `&89`–`&8B` `DE` is both the FCB pointer and the logical sector, so the device name must be
  at sector + 1.
- `A` and the flags of the routine reach the caller. `&F89B` is set from a table with index `A`, even
  on success.
- The dispatcher restores port `&31` and sets `&28` to 0 before it returns. `C` = `&89` therefore
  gives the address, but the bank is no longer selected (`&49F9`).

`INIT"Sn:"` (`#3b`):

- ERROR 103 has further causes: a file on the disk with `F` or `M`, S0 BASIC not empty with `M` or
  when the slot extends S0, or a slot program area that may not be removed.
- `INIT` needs `&F89C` = 0, otherwise ERROR 26.
- With `F` above 256 KB the ERROR 103 skips `SSLOTMP` and the rest of the memory set-up.

Size limits:

| Point | Behaviour |
|-------|-----------|
| `INITMDSK` `&4AF6` | Pages − pages kept for user RAM > `&10` returns `CF` = 1, ERROR 103 at `#3b,&6367` |
| `INIT"S2:","M"` | Ignores this result (`#3b,&6494`). User RAM is set up, the RAM disk has no valid header |
| `GET RAMSIZ` `&4E7E` | Counts up to `&40` pages = 1 MB |
| `GET DISKSIZ` `&4E15` | Stops at the first mirrored page, a module in 256K mode gives `&10` |
| `SET ID` `&4D1E` | No size check. The second FAT pass is only right with `FATSIZ` = 1 |
| `SECTSET` | Up to `&40` pages |

With 32 KB of user RAM in front (base page 2), a 1 MB module has room for 992 KB.

Header and media ID at mount (`&4F13`):

- A header is searched in pages 0–2 of the slot. It needs `&55` at `+0`, `&01` or `&81` at `+7`, and
  a sum of 0 over `&20` bytes.
- The disk is writable if `+7` has `b7` set and `&807F` can be written.
- S1 takes media IDs up to `&F1`. S2 takes IDs up to `&F8` from the ROM table, higher IDs from the
  header, so `&F9`–`&FF` work.
- For these IDs the ROM copies `&12` bytes of the header to `&FC77`. Sectors per track is not
  copied. No ROM addresses `&FC89` directly. It decides whether `LOGREAD` and `LOGWRITE` work on
  media IDs from `&F9`. `[ROM]` The reset clears `&FC00`–`&FCAF` (`#3a,&50E4`, `CALL &4002` with
  `A` = `&00` or `&01`). `[OBS]` `&FC89` is `&00` after power-on, and a value set by hand stays
  through `INIT`, `SAVE`, `LOAD` and `FILES` (emulator, original ROM). `[RESOLVED]` `LOGREAD`
  and `LOGWRITE` do not work with `&FC89` = `&00` on media IDs from `&F9`. `[ROM]` The sector path
  has a fixed geometry of 8 sectors per track and 4 tracks per 16K page (`#3a,&4C80`, `#3a,&4CD3`),
  and all rows of the media table have `&08` at offset `&12`. `&4DF6` divides the logical sector by
  `&FC89`. With `&00` it gives track `&FF` and the low byte of the logical sector as the sector, so
  the access misses. Only `&08` is right. Not checked in the emulator.

Access beyond one sector:

- `LOGREAD` and `LOGWRITE` use sectors per track, also when called by file access (`&4DF6`).
- A transfer that runs past a sector end stops at a current cluster above `&EF` (`&5A84`).
- 256-byte records never reach these two cases, as they stay inside a sector. Only other record
  sizes and direct `LOGREAD` or `LOGWRITE` calls can.
- After a data transfer port `&28` is 0, also with base page 2 (`&4FEB`). Each file function selects
  the base page first, so only a FAT access within the same call could be affected (`&5A8E`).

Write path and free space:

- Clusters are allocated from the current position up to `MAXCLS` − 1, then once from cluster 1
  (`&5B37`). The cluster count is `MAXCLS` − 1, as used by the sizes in the format table.
- File positions are 32 bit, sector and cluster counters 16 bit. The write path has no size check.
- The FAT checksum is the sum of `&200` bytes when written (`&5BD3`) and of `&100` bytes at mount
  (`&4F52`). Both agree, as FAT bytes from `&100` up are 0 in every format.
- `DSKF` (`&713C`) multiplies sector size, sectors per cluster and free clusters to 32 bit, then
  converts high word × 65536 + low word to BCD.

## Data input and output in BASIC

Only the format on the file (TR 5.6 p.168–170):

- `PRINT #n,a,b`: 20-byte units, numbers right-justified.
- `PRINT #n,a;b`: items follow each other.
- Line end: CR+LF unless a comma or semicolon follows.
