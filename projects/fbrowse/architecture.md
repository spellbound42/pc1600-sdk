# fbrowse — Architecture

How FB works. The IDs refer to `requirements.md`, code, build and tests are in
`implementation.md`.

## Platform

- Targets `FB.BIN` and `FBD.BIN` (see below), C with SDCC on the SDK (`crt0`,
  `libpc1600.lib`), auto-start address `CODE_LOC` in the header: `BLOAD` starts it, `CALL` at
  `CODE_LOC` starts it again.
- SDK modules in use: `rom/file` (FCB, `SEARCH FIRST/NEXT`, `OPEN`, `SEQUENTIAL RD/WR`, `CREATE`,
  `CLOSE`, `DELETE`, `RENAME`, `GET ALLOC`), `rom/display`, `rom/keyboard` (with `KBUFSET`),
  `rom/bankcall` (FBD, MEP), `util/file`, `util/format`, `util/input`, `util/system`.

## Variants and memory (W1–W3)

| Variant | Needs | Code | Data and entries | E1 |
|---------|-------|------|------------------|----|
| `FB.BIN` | nothing | from `&C0C5` | behind the code, up to the work areas | no |
| `FBD.BIN` | RAM of at least 16 KB in S1 as extension memory (S0 from `&8000`) | from `&80C5`, in S0 | from `&C0C5`, internal RAM | yes |

- One source, the switch `FEATURE_DIRS` (`-DFEATURE_DIRS`) adds E1. The Makefile builds both.
- FBD keeps its data in the internal RAM (page 3): the ROM switches page 2 to S2 while it reads
  the RAM disk and to bank 6 while it draws, so buffers it gets in page 2 would vanish. The code
  in page 2 is safe: the ROM returns to it with the banks restored.
- Both variants may overwrite a BASIC program in memory.

## Screen layout

26 columns × 4 lines. Line 0 is the header line, line 3 the menu line, 2 lines remain for the
list. UP/DN hides the header line, RCL the menu line, each gives one more line to the list:

| Header line | Menu line | List lines |
|-------------|-----------|-----------:|
| on | on | 2 (start) |
| off | on | 3 |
| on | off | 3 |
| off | off | 4 |

### Split view (V1)

```
S2: 12 Files|S3:  5 Files   <- header line, inverted except the separator
FILENAME.EXT|GAME    .BAS
TEST    .BIN|DATA    .TXT
 CPY DEL REN DEV ALL        <- menu line, labels inverted
```

- Header line (V5): device and number of files per pane (`1 File`, `12 Files`), inverted up
  to the separator and from it to the right edge. An active filter: `*` between the count and `Files`, `S3:  2*Files` (E3). It stays in place. UP/DN hides and shows it.
- Columns: left name 0–11, separator `|` in 12, right name 13–24, column 25 free. An 8.3 name
  takes exactly 12 characters in the `FILENAME.EXT` layout.
- Marks: the name inverted.
- Cursor: the blinking ROM cursor, type `&02` (blinking square), on the first character of the
  name, in the active pane only. It also shows which pane is active. The same in the zoom views
  (column 0).
- An empty pane shows `no device` and the key that chooses one.
- Directories (E1) come first, then files, each in the order of the device. A directory shows `/`
  instead of the dot, so its full name stays visible: `GAMES   /` for `GAMES`, `GAMES   /DIR`
  for `GAMES.DIR`, while the file `GAMES.DIR` shows `GAMES   .DIR`. `/` as in the MEP path. Zoom level 1 shows
  `<DIR>` instead of a size. `12 Files` counts files only.

### Zoom level 1 (V2)

```
S2: 12 Files      96K free  <- header line, inverted
FILENAME.EXT P     1,234
GAME    .BAS     123,456
 CPY DEL REN DEV ALL
```

```
S3:/DEV/ASM      12 Files   <- S3 shows the path, cut at the front if too long: S3:…/DEV/ASM
TOOLS   /          <DIR>
GAME    .BAS     123,456
 CPY DEL REN DEV ALL ..
```

- Columns: name 0–11, `P` (protected) in 13, size right aligned in 15–25 (11 characters, 9 digits
  with thousands commas).
- The header line also shows the free space in KB (one `GET ALLOC`), "n/a" if not supported.
- In zoom level 1 S3 shows the path, the other devices show the free space. On S3 the free space
  is "n/a" anyway (C5). The split view keeps `S3: 12 Files`, the path needs more room than 12
  columns. An active filter shows its mask at the right edge instead of the free space or, on S3,
  the count; the path gets the rest of the line (E3).
- Cursor and marks as in the split view.

### Zoom level 2 (V3)

One file per screen.

```
FILENAME.EXT           P
1,048,576  26-11-24 13:45
BIN #2,&8000 RUN #2,&8003
 CPY DEL REN         ESC
```

| Line | Content |
|------|---------|
| 0 | Name, `P` at the right end if protected |
| 1 | Size, date and time `YY-MM-DD hh:mm` |
| 2 | Type with details, from the file header (see [File type](#file-type-v3)) |

Line 2 by header:

| Header | Line 2 |
|--------|--------|
| Binary with autostart | `BIN #2,&8000 RUN #2,&8003` |
| Binary without autostart | `BIN #2,&8000 NO RUN` |
| BASIC tokenized | `BASIC TOKENIZED` |
| ASCII, first line starts with a line number | `BASIC ASCII (GUESS)` |
| ASCII, otherwise | `TEXT (GUESS)` |

Bank and address in the notation of the documentation (`#2,&8000`).

Date and time from the directory entry, FAT format (`docs/curated/iocs-files.md`, TR 3.3.1 p.47):

- Seconds are not shown.
- Year field 0 (1980) is shown as `--`, e.g. `--11-24 13:45`. Files created on S2 or X may carry
  year 0. S3 has the time stamps of the host files.
- Date 0 altogether: `--`.

### Menu line (V4)

- The labels sit under the keys F1–F6, which have a fixed spacing. Column 0 free, then
  per key a 3-character label, inverted, one blank between the labels, 2 free columns at the end:
  1 + 6 × 3 + 5 + 2 = 26. The label of F(k+1) starts at column 1 + 4k.
- A key without a function in the current state shows an empty field and does nothing.
- The labels are inverted, the blanks between them are not.
- RCL hides and shows the menu line, like RCL for the RESERVE keys. The function keys work also
  when it is hidden. A dialog (question, name input, error, copy progress) shows it in any case,
  afterwards the setting applies again.

## Start and device choice (V7, O3)

- Always start in the split view. No automatic zoom: a view that changes by itself hides the
  mode from the user. Zoom stays a deliberate action.
- Left pane S2, active. Right pane: the first present device of S3, X, found by one
  `SEARCH FIRST` each (a missing device answers at once with "device does not exist"). None
  present: empty.
- A context key `DEV` cycles the device of the active pane: S2 → S3 → X → empty → S2, skipping
  missing devices and the device of the other pane (O3). Empty is the way to deselect a device.

## Key model

- F1–F6 with a table per view and state: label and action. The menu line is drawn from the same
  table, so the display and the meaning cannot diverge.
- Input through `KEYGET`. Dialogs answer through the function keys as well, not through Y/N keys.

### Fixed keys

Keys without a label in the menu line.

| Key | Action |
|-----|--------|
| Up, down | Move the cursor, scroll. Zoom level 2: previous or next file |
| Left, right | Switch the pane (split view) |
| SPACE | Mark or unmark, then the cursor moves one line down |
| MODE | Switch between split view and zoom level 1 (Q15) |
| ENTER | On a directory: change into it (E1). On a file: load it after a confirmation (E2). Directories `FBD.BIN` only. In a dialog or the name input: OK |
| BS | Name input only: delete a character |
| CL | Name input only: clear the field, the input stays open |
| BREAK | End the program (O5), the only way to end it. During a copy: cancel after the current record |
| UP/DN | Hide or show the header line (V5), not in a dialog |
| RCL | Hide or show the menu line (V4), not in a dialog |
| `/` | S3: change to the root (E5), `FBD.BIN` only |
| `+` | S3: as ENTER, on a directory only (E5), `FBD.BIN` only |
| `-` | S3: go up one level (E5), `FBD.BIN` only |
| `*` | S3, X: read the active pane again (E6) |

### Function keys per state

| State | F1 | F2 | F3 | F4 | F5 | F6 |
|-------|----|----|----|----|----|----|
| Split view, zoom level 1 | `CPY` | `DEL` | `REN` | `DEV` | `ALL` | `FLT` in `FBD.BIN` (E3), else empty |
| Zoom level 2 | `CPY` | `DEL` | `REN` | | | `ESC` |
| Dialog: target exists | `YES` | `NO` | `ALL` | | | `ESC` |
| Dialog: confirm (delete, copy) | `YES` | | | | | `ESC` |
| Name input | | | | | | `ESC` |
| Error message | `OK` | | | | | |

- In a dialog, the name input or zoom level 2 F6 is `ESC`. One table for split view and zoom
  level 1. The menu line does not depend on the row under the cursor (Q15).
- `ALL` marks all files of the active pane, or unmarks them if all are marked.
- In zoom level 1 `CPY` copies to the device of the hidden
  pane, so the confirmation names the target, e.g. `COPY 3 FILES TO S3:?`.
- Name input (rename, filter): input line above the menu line, the old name or the current mask
  as default. ENTER confirms, BS deletes a character, CL clears the field, F6 `ESC` cancels.
  SHIFT switches the SHIFT symbol for the next key, so `KEYGET` gives `?` for SHIFT `/`. Checked
  with `sdkPathToFcb`, a new name without wildcards.
- Filter (E3, Q21): the mask goes through `sdkPathToFcb` into 11 bytes with `?`. `paneRead`
  compares each file name with it, `?` matches any character, the DIRMODE pass is not filtered.
- Copy progress in the bottom line: `n/m FILENAME.EXT`.

## Data model

- Per pane: device, list of entries, cursor, scroll offset, mark bits.
- List entry: name and extension (11 bytes) plus a flag byte (protect, mark), 12 bytes. The
  subdirectories are the first rows of the list, the pane counts them. 64
  entries (L1) take 768 bytes per pane, 128 in `FBD.BIN` 1536 bytes. They lie behind the data: at the start FB gives each pane
  as many entries as fit below the work areas of the peripherals (`PTRG`), at most 64 (`FBD.BIN`:
  128). A CE-1600F takes 1065 bytes there and leaves 32 in `FB.BIN`, `FBD.BIN` keeps 128. Size and date are read
  again for zoom level 1 and 2 from the directory entry.
- More entries than fit: the list stops, the pane shows "list truncated". Reading again on every
  scroll was rejected as too slow on the MEP.

## Copy (F1, F2)

- Source FCB and target FCB (313 bytes each with buffer), record by record with
  `SEQUENTIAL RD/WR` (256 bytes).
- The MEP rule (one file open for reading, one for writing) fits this flow.
- Source and target are always different devices (O3), so the target name is the source name.
- Target exists: ask per file (overwrite, skip, all, cancel).
- Attribute and date/time of the copy: the default of the API, no extra handling.
- A copied file and a file answered with `NO` lose their mark. After an error or a stop the
  rest stays marked, a second `CPY` goes on there.
- On an error: close both files, delete the incomplete target, report.

## File type (V3)

From the 16-byte file header, see `docs/curated/iocs-files.md` "File formats". It costs one `OPEN`
plus one `RD` per file, so it is read in zoom level 2 only, not for the list.

| Header | Type | Details shown |
|--------|------|---------------|
| `+&00` = `&FF`, mode `+&04` = `&10` | binary | load address, bank, autostart (or none) |
| `+&00` = `&FF`, mode `+&04` = `&21` | BASIC tokenized | size |
| `+&00` ≠ `&FF` | ASCII | size |

ASCII files carry no type mark. Heuristic: a first line that starts with a line number is shown as
BASIC ASCII, otherwise as text. The display marks the type as a guess.

## Device capabilities (D5)

- Function not supported (error bit `&10`) is a normal answer, not a failure: e.g. free space and
  protect on S3 (MEP). The display shows "n/a".

## S3 directories (E1, `FBD.BIN`)

- MEP API, same for r3 and r4 and in the emulator host drive: `CDIR` at `#7,&4020` (DE = path,
  B = length; prompt at `&FB10`, CF and error number in `&F89B`; FBD clears `&F89B` before the
  call and checks it after), `DIRMODE` `#7,&4023` and
  `FILEMODE` `#7,&4026` switch `SEARCH FIRST/NEXT` between subdirectories and files.
- `DIRMODE` + `SEARCH FIRST/NEXT` reads the subdirectories, `FILEMODE` + the same the files. Each
  reading of an S3 pane is two passes. `FILEMODE` is always restored, also after an error.
- `CDIR` with the name changes into a subdirectory, `CDIR ".."` goes up. The prompt at `&FB10`
  gives the path (`S3:/DEV/ASM>`, up to 26 characters, end `&0D`). `CDIR "."` reads it at the
  start. The root is `S3:>` on the MEP r4, `S3:/>` on the MEP r3. FBD shows the prompt as it
  comes and finds the root by its length. `-` does nothing there (`CDIR ".."` in the root is an
  error). `CDIR "/"` changes to the root.
- Each reading of an S3 pane starts with `CDIR "."`, if it fails with `CDIR "/"` without an
  error. So refresh (E6) shows the root if the current directory is gone.
- A failing `CDIR` (directory gone, stick removed) shows `NAME: no directory` and reads the list
  again.
- Calls into bank 7 page 1 go through the SDK bank call (`rom/bankcall`), only if `&F0AE` b0
  shows a module in bank 7 (the MEP). `CDIR` takes registers and has its own few lines of
  assembler.
- Directories cannot be marked, `ALL` marks files only, `CPY`, `DEL`, `REN` without marks on a
  directory do nothing (Q16). A change of directory reads the list again, marks are lost (Q17).
- At most one pane shows S3 (O3), so the directory belongs to that pane (C6). The directory shown
  last stays current after the end.

## Load (E2)

- ENTER on a `.BAS` or `.BIN` file shows the command as the question, `LOAD"S3:NAME.BAS"?`, with
  the confirm menu (`YES`, `ESC`). The question is built once and becomes the command.
- On YES FB ends as with BREAK and then puts the command with `KBUFSET` (`&016C`) into the key
  buffer: `LOAD"S3:NAME.BAS"` or `BLOAD"S3:NAME.BIN"` and `&0D`. BASIC reads it as typed input
  after FB returns. `KBUFSET` comes last: `sdkWaitKeyRelease` clears the key buffer.
- `.BAS` gives `LOAD`, `.BIN` `BLOAD`. ENTER on any other file does nothing. Loaded only, not
  started.
- On S3 the current directory is the one shown (E1), so the command needs no path.
- `LOAD` and `BLOAD` may write over the code of FB. FB has ended by then.
- The key buffer holds key codes, `KEYGET` converts them with the SHIFT or KBII table if
  their status is on. With no status on, ASCII text such as `"` and `:` arrives unchanged
  (emulator).
