# Floppy Disk

CE-1600F 2.5 inch floppy disk. File level access is in `iocs-files.md`. Ports in `ports.md`.

## Format

From TR 3.8.1–3.8.2 p.94–95.

| Item | Value |
|------|-------|
| Tracks per side | 16 |
| Sectors per track | 8 |
| Bytes per sector | 512 |
| Sectors per FAT | 1 |
| FATs | 2 |
| Sectors per cluster | 1 |
| Files per side | 48 |
| Logical sectors | 0–127 |

| Logical sector | Content |
|----------------|---------|
| 0 | Boot sector |
| 1 | FAT |
| 2 | FAT, back-up |
| 3–5 | Directory |
| 6–127 | Data, clusters 1–122 |

The first FAT byte is the format ID `&F2`. Then 122 bytes, one per cluster:

| Value | Meaning |
|-------|---------|
| `&00` | Not used |
| `&01`–`&7A` | Next cluster |
| `&FF` | Last cluster `[OCR?]` |

The OCR of TR p.95 reads `FOH` for the last cluster. TR p.56 and SH B14 p.47 give `&FF`.

Directory entry: see `iocs-files.md`.

## Calling the disk IOCS

1. Set the parameters.
2. Set the IOCS number in `C`.
3. `CALL #5,&4008`.

The work area must be reserved first (TR 3.8.4 p.97). The drive number is `&01` = X, `&02` = Y.

`[RESOLVED]` SH B13 p.45 gives bank 4. TR 3.8.4 p.97 and the ROM layout in `memory.md` give
bank 5. `[ROM]` Bank 5 is right. `#4,&4000` holds the header of the printer ROM, its `&4008` is
`JP &5068`, the printer IOCS. The disk ROM has its header at `#5,&4000`, its `&4008` is
`JP &431B`, the disk IOCS.

Errors: `CF` = 1, `A` = error bits.

| Bit | TR 3.8.4 p.97 | SH B13 p.45 |
|-----|---------------|-------------|
| `b7` | Other, e.g. no disk | No disk in the drive |
| `b6` | Low battery | Same |
| `b5` | Write protected | Same |
| `b4` | Head seek error | Track not found |
| `b3` | Sector not found | Same, not formatted |
| `b2` | – | End of file passed |
| `b1` | Access error | Read or write error |
| `b0` | Not ready or time-out | Hardware error |

## Routines

From TR 3.8.4 p.97–102. Affected: all registers except the background registers, unless
stated.

| No. | Name | Function | Input | Output |
|-----|------|----------|-------|--------|
| `&80` | `DSKINIT` | Initialize the drive | `A` = drive | |
| `&81` | `CNCTDRV` | Number of drives | | `A`. Affected `AF`, `BC`, `IY` |
| `&82` | `RESTORE` | Head to track 0 | `A` | |
| `&83` | `FORMAT` | Format the disk | `A` | |
| `&84` | `DREAD` | Read sectors | `A`, `B`, `D`, `E`, `HL` | |
| `&85` | `DWRITE` | Write sectors | `A`, `B`, `D`, `E`, `HL` | |
| `&86` | `DVERIFY` | Verify sectors | `A`, `B`, `D`, `E`, `HL` | Verify error: `A` = `&00`, `B` = sectors not verified |
| `&87` | `GETDRVST` | Drive state | `A` | `A`, see below. `CF` = 1: not connected |
| `&88` | `HFREAD` | Read first 256 bytes of a sector | `A`, `D`, `E`, `HL` | |
| `&89` | `HFVERIFY` | Verify first 256 bytes | `A`, `D`, `E`, `HL` | Verify error: `A` = `&00` |

`B` = number of sectors, `D` = track (`&00`–`&0F`), `E` = sector (`&00`–`&07`), `HL` = memory.
Transfers can cross tracks. Invalid track or sector numbers are not guaranteed to work.

`GETDRVST` result (TR p.101):

| Bit | Meaning |
|-----|---------|
| `b7` | Drive not ready |
| `b6` | 0 = write protected. Valid if `b3` = 1 and `b7` = 0 |
| `b3` | Disk in the drive |
| `b2` | Door opened since the last disk IOCS. Valid if `b0` = 0 |
| `b0` | Drive in operation |

`[CONFLICT]` `b2`: the SH says valid if `b0` is set. `[ROM]` `GETDRVST` (`#5,&49C2`) reads port
`&78` (drive I) or `&70` (drive II) and sets `b2` also from `b6` of port `&7A` or `&72`, then masks
with `&CD`. `b2` is the OR of `b2` of the status port and the disk-changed bit. The ROM has no
condition on `b0`. `[OPEN]` The validity rule on hardware.

## Power-on

From TR 3.8.5 p.103.

1. Check the drive, reserve the work area.
2. Read the boot sector. If the fourth byte is `&C3`, start at the 33rd byte of sector 0.
3. In RUN mode search for `AUTORUN.BAS`, load and run it.

## Disk buffer `[SH]`

Reserved at reset (`CALL &4002`, `A` = `&00` or `&01`). Start address in `&F038`
(SH B14 p.51).

| Offset | Content |
|--------|---------|
| `+&000` | Copy of a data or directory sector |
| `+&200` | `&01` block of X present, `&02` block of Y |
| `+&201` | Name of the file present |
| `+&20C` | `&00` = buffer unchanged |
| `+&20D` (2) | Logical number of the sector present |
| `+&20F` | FAT of Y |
| `+&310` | FAT of X |

Control area, pointed to by `IY` in the disk routines (SH B14 p.52):

| Offset | Content |
|--------|---------|
| `+&00` (2) | Media ID start, X |
| `+&02` (2) | FAT start, X |
| `+&05` | FAT checksum, X |
| `+&06` (2) | Media ID start, Y |
| `+&08` (2) | FAT start, Y |
| `+&0B` | FAT checksum, Y |
| `+&0C` | Connected drives |
| `+&0D` | Last drive, `&01` X, `&02` Y |
| `+&0F` | `b2` port `&70`–`&73`, `b1` port `&78`–`&7B`, `b0` abort on error |
| `+&10` | Attribute mask for `SET` |
| `+&11` | Retries on read or write error |
| `+&12` (2) | Jump for an invalid function code in `C` |
| `+&14` (2) | Stack pointer on abort |
| `+&16` | Port address, `&70` or `&78` `[OCR?]` |

Media ID data of the disk is in ROM, see `iocs-files.md`.
