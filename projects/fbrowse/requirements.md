# fbrowse — Requirements

What FB does. How it works is in `architecture.md`, code, build and tests in `implementation.md`.
The IDs serve references within these documents.

## Goal

A simple file browser for the PC-1600, modelled on the classic two-pane file managers of the DOS
era: two devices side by side, see what is on them, mark files and copy them to the other side.
Built on the SDK only, as its sample application.

## Constraints

- C1: LCD with 4 lines of 26 characters (156 × 32 dots).
- C2: Keyboard with the function keys F1–F6, cursor keys, SPACE, ENTER, BREAK, RCL, UP/DN, `/ + - *`, letters and digits.
- C3: The PC-1600 knows file names in 8.3 format only and has no notion of directories.
- C4: All file access goes through the standard IOCS file routine `FILE` (`&01DE`), for every
  device in scope.
- C5: Devices differ in the file functions they support. On S3 the MEP modules (r3, r4) answer
  `GET ALLOC` (DSKF) and `SET ATTRB` (SET "P") with an error, and keep only one file open for
  reading and one for writing (MEP manuals). The emulator's S3 host drive supports both functions.
- C6: On S3 the current directory is global for the whole device (MEP). Two panes on S3 would always
  show the same directory.
- C7: The MEP module returns names of files and directories in 8.3 format only. r3 maps longer
  names to short names with a hash code (as FAT16), r4 leaves them out. Hidden directories and
  "." and ".." are not returned.
- C8: Most PC-1600 have a RAM module of at least 16 KB in S1. As extension memory (S0) it gives
  RAM from `&8000`.

## Requirements

### Devices

| ID | Requirement |
|----|-------------|
| D1 | `S2:` (RAM disk or ROM module in slot 2) |
| D2 | `S3:` (MEP module r3/r4, in the emulator the host drive), top level or current directory only. The alias `Y:` is not used |
| D3 | `X:` (CE-1600F) |
| D4 | A device that is missing or has no media is shown as such, without a crash or a hang |
| D5 | A file function the device does not support shows "n/a" and is no error |

Out of scope: `S1:`, `COM`, `CAS`.

### Views

| ID | Requirement |
|----|-------------|
| V1 | Split view: both panes side by side, one of them active. Each pane shows its device and the file names |
| V2 | Zoom view: one pane over the full width, the other hidden. Name plus file size. MODE switches between split view and zoom view |
| V4 | A bottom line shows the current meaning of the function keys (menu line), visually set apart from the file list. RCL hides and shows it, it is on at the start. A dialog always shows it |
| V5 | A header line shows the device, the number of files and in the zoom view the free space. The UP/DN key hides and shows it, it is on at the start |
| V6 | Lists longer than the screen can be scrolled |
| V7 | Start: split view, left pane S2 and active. Right pane: the first present device of S3, X, else empty |

### Operation

| ID | Requirement |
|----|-------------|
| O1 | Context-sensitive function keys F1–F6. Their meaning depends on the view and the state, and the menu line shows it |
| O2 | Cursor keys move within a pane and switch between the panes |
| O3 | Choose the device of each pane, or leave the pane empty. The two panes never show the same device |
| O4 | Mark and unmark files, one by one |
| O5 | Leave the program cleanly back to BASIC with BREAK |
| O6 | Jump with a letter or digit key to the next entry of the active pane whose name starts with it |

### Operations

| ID | Requirement |
|----|-------------|
| F1 | Copy the marked files, or the file under the cursor, to the device of the other pane |
| F2 | If the target file exists, ask per file: overwrite, skip, all, cancel |
| F4 | Delete the marked files, or the file under the cursor, with one confirmation for all |
| F5 | Rename the file under the cursor |
| F6 | Errors (device full, file exists, protected file, no media) are shown in plain text and leave the device in a consistent state |
| F7 | Refresh the lists after each operation |
| F8 | No wildcards in the user interface |

### Variants

| ID | Requirement |
|----|-------------|
| W1 | A base variant runs on a PC-1600 without RAM expansion and offers all functions but E1, E3, E4 and E5 |
| W2 | An extended variant needs a RAM module of at least 16 KB in S1 as extension memory (C8) and offers all functions |
| W3 | Both variants come from one source |

### Limits

| ID | Requirement |
|----|-------------|
| L1 | At most 64 entries per pane in the base variant, 128 in the extended variant, directories included. With a CE-1600F, which takes RAM below the work area, at least 32 in the base variant. More entries give the hint "list truncated" |

### Further functions

| ID | Requirement |
|----|-------------|
| E1 | Extended variant (W2): S3 directory navigation: the subdirectories are listed before the files and can be told from them. ENTER on a subdirectory changes into it, a key goes back up. The current path is shown. The directory current at the start is shown first, the directory shown last stays current after the end |
| E2 | Load a program. ENTER on a file asks with the command, e.g. `LOAD"S3:NAME.BAS"?`, on YES the browser ends and BASIC loads the file: `.BAS` with `LOAD`, `.BIN` with `BLOAD`. Other extensions are not loaded. The program is loaded, not started |
| E3 | Extended variant (W2): filter per pane with a mask, `?` for one character, `*` for the rest of the name or the extension. The subdirectories are not filtered. The header line shows an active filter |
| E4 | Extended variant (W2): sorted lists, the subdirectories and the files each in name order. The device order is lost, also the order of creation on S2 and X |
| E5 | Extended variant (W2): keys for S3 directories on the arithmetic key column: `/` changes to the root, `+` changes into the directory under the cursor (as ENTER, nothing on a file), `-` goes up. Other devices: no effect |
| E6 | Refresh with `*` on S3 and X: the list of the active pane is read again, e.g. after a change of the medium. Marks are lost, the cursor goes to line 1. S3: if the current directory is gone, the root is shown without an error. Other devices: no effect |

## Decisions

| ID | Topic | Decision |
|----|-------|----------|
| Q2 | Copy within the same device | Not offered: the panes show different devices (O3), no directory shared by two panes (C6) |
| Q15 | Keys for views and directories | Display keys switch the display: MODE view (split, zoom), UP/DN header line, RCL menu line. ENTER or `+` goes into a directory, `-` goes up, `/` to the root. F6 is `FLT` in `FBD.BIN` (E3), in a dialog `ESC`. ENTER on a file loads it (E2). The menu line does not depend on the row under the cursor |
| Q16 | Operations on directories | Directories cannot be marked, `ALL` marks files only. `CPY`, `DEL`, `REN` without marks on a directory do nothing |
| Q19 | Load (E2) | `LOAD` or `BLOAD` by the extension, not by the file header: `.BAS`, `.BIN` only, `BLOAD` rejects a file without a binary header (ERROR 157 in the emulator) |
| Q20 | Keys `/ + - *` | Second keys for directory functions (E5) and refresh (E6), not shown in the menu line, described in the manuals. `*` in both variants |
| Q21 | Filter (E3) | F6 `FLT`, input as for REN, starting with the current mask. CP/M syntax as `FILES`: `*` fills the rest of its part with `?`, no `*` inside a part; without a dot any extension (`TEST*` is `TEST*.*`). Empty = no filter. Checked while reading, not by `SEARCH FIRST/NEXT`, so the subdirectories stay and all devices behave the same. Stays on a change of directory, `DEV` clears it. Marks are lost, `ALL` marks the filtered files |
| Q22 | Jump by letter (O6) | `A`–`Z` and `0`–`9`, other keys as before. SML has no effect in FB, the keys give upper case. Searches from the row after the cursor to the end, then from row 1, so each further press reaches the next match. Subdirectories count. Only the entries shown, so an active filter limits it. No match: the cursor stays, a beep. Marks unchanged. Not in a dialog or the name input. Both variants, not shown in the menu line, described in the manuals |
