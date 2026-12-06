# SHARP PC-1600 File Browser "FB" [(by spellbound)]{.by}

Two-pane file manager for S2, S3 and X

![FB: S2 on the left, S3 on the right, DATA.BIN marked](images/split.png)

FB shows two devices side by side. You see what is on them, mark files and copy, delete or rename
them. FB also loads BASIC programs and binaries.

| | `FB.BIN` | `FBD.BIN` |
|---|---|---|
| Needs | nothing | a RAM module of at least 16 KB in S1 as extension memory (S0) |
| Start | `BLOAD"__:FB.BIN"` | `BLOAD"__:FBD.BIN"` |
| Start again | `CALL &C0C5` | `CALL &80C5` |
| Subdirectories on S3 | no | yes |
| Sorted lists | no | yes |
| Filter | no | yes |
| Files per pane | 64, 32 with a CE-1600F | 128 |

Supported devices: `S2:` (RAM disk or ROM module), `S3:` (MEP module) and `X:` (CE-1600F).

> **IMPORTANT**
>
> - `BLOAD` and `CALL` can overwrite a BASIC program in memory. Save it first.
> - The two panes never show the same device.

## 1 The screen

| Line | Content |
|------|---------|
| Header line | Device and number of files per pane |
| List | File names. The cursor is in the active pane, marked files are inverted |
| Menu line | The meaning of the function keys F1–F6 |

UP/DN hides or shows the header line, RCL the menu line. Each hidden line gives the list one more
line. The function keys work also with the menu line hidden, as the RESERVE keys of the PC-1600.

MODE switches to the zoom view: the active pane over the full width, with the size of each file and
`P` for a protected file. The header line shows the free space, or with `FBD.BIN` on S3 the path.

::: {.shots}
![Zoom view of S3 in FBD.BIN: path, directories and file sizes](images/zoom.png)

![Header line and menu line hidden: four list lines](images/hidden.png)
:::

## 2 What do you want to do?

| Task | How |
|------|-----|
| Move in the list | Up, down |
| Jump to a name | A letter or digit: the cursor jumps to the next entry starting with it. Press it again for the next match, after the last one it starts again with the first. No match: a beep |
| Switch the pane | Left, right (split view) |
| Choose a device | F4 `DEV`: S2, S3, X or none, in turn. Only devices that are present, and not the one of the other pane |
| Mark files | SPACE marks or unmarks the file under the cursor and moves down. F5 `ALL` marks all files, or unmarks them if all are marked |
| Copy | F1 `CPY` copies the marked files, or the file under the cursor, to the device of the other pane. BREAK stops a running copy |
| Delete | F2 `DEL`: the marked files, or the file under the cursor |
| Rename | F3 `REN`: enter the new name for the file under the cursor |
| Load a program | ENTER on a `.BAS` or `.BIN` file. FB asks with the command, e.g. `LOAD"S3:HELLO.BAS"?`. YES ends FB and BASIC loads the file |
| Change the directory (`FBD.BIN`) | ENTER or `+` on a subdirectory goes into it. `-` goes up one level, `/` goes to the root |
| Read the list again, e.g. after a change of the stick or the disk | `*` on S3 or X. The marks are lost |
| Filter the list (`FBD.BIN`) | F6 `FLT`: enter a mask with wildcards (e.g. `*.BAS`, `GAME?.*`, `TEST*`). `?` stands for one character, `*` for the rest of the name or the extension (`?` is SHIFT `/`). An empty mask ends the filter. Subdirectories are always shown. The header line shows `*` between the count and `Files`, e.g. `S3:  2*Files`, the zoom view the mask. F4 `DEV` ends the filter |
| See sizes and free space | MODE |
| End | BREAK |

::: {.shots}
![Copy two marked files](images/copy.png)

![Load a program](images/load.png)
:::

`FBD.BIN` lists the subdirectories of S3 first, with `/` instead of the dot, e.g.: `TOPGAMES/`. They cannot be marked, copied, deleted or renamed. The directory shown last stays
the current one after the end.

::: {.shots}
![Filter `*.BAS` on S3 in the split view](images/filter-split.png)

![Filter `*.B*` on S2 in the zoom view](images/filter.png)
:::

## 3 Keys

| Key | Function |
|-----|----------|
| Up, down | Move the cursor, scroll the list |
| Left, right | Switch the pane (split view) |
| SPACE | Mark or unmark the file, then move down |
| MODE | Switch between split view and zoom view |
| ENTER | Load a `.BAS` or `.BIN` file. `FBD.BIN`: go into a subdirectory |
| F1–F6 | As shown in the menu line, see below |
| UP/DN | Hide or show the header line |
| RCL | Hide or show the menu line |
| `+` | `FBD.BIN`, S3: go into the subdirectory under the cursor |
| `-` | `FBD.BIN`, S3: go up one level |
| `/` | `FBD.BIN`, S3: go to the root |
| `*` | S3, X: read the list again. With `FBD.BIN` on S3: the root if the directory is gone |
| A–Z, 0–9 | Cursor to the next entry starting with the character |
| BREAK | End FB. During a copy: stop the copy |
| BS, CL | Name input, filter: delete a character, clear the field |

All keys except MODE, UP/DN and RCL act on the active pane.

## 4 Menus

| Situation | F1 | F2 | F3 | F4 | F5 | F6 |
|-----------|----|----|----|----|----|----|
| List | `CPY` | `DEL` | `REN` | `DEV` | `ALL` | `FLT` (`FBD.BIN`) |
| Question: copy, delete, load | `YES` | | | | | `ESC` |
| Target file exists: `Replace NAME.EXT?` | `YES` | `NO` | `ALL` | | | `ESC` |
| Name input (rename, filter) | | | | | | `ESC` |
| Message | `OK` | | | | | |

`NO` skips this file, `ALL` replaces it and all further files without asking, `ESC` stops the copy.
The name input takes the new name with ENTER.

## 5 Messages {.newpage}

A message names the file and the reason, e.g. `GAME.BAS: protected`.

| Text | Meaning |
|------|---------|
| `protected` | The file is protected and cannot be deleted |
| `exists` | A file with the new name exists already |
| `invalid name` | The name is not a valid 8.3 name, or it holds `?` or `*` |
| `not found` | The file is gone |
| `device full` | No room left on the target device |
| `no target device` | The other pane shows no device |
| `no directory` | `FBD.BIN`: the subdirectory is gone |
| `no device`, `no media` | The device is missing, or has no disk or stick |
| `unsupported` | The device does not support the function |
| `access error`, `error` | Another error of the device |

In the list and the header line:

| Text | Meaning |
|------|---------|
| `<no files>` | The device has no files |
| `<F4: DEV>` | The pane shows no device, F4 chooses one |
| `<truncated>` | More files than fit in the list |
| `<DIR>` | Zoom view: a subdirectory |
| `n/a` | Zoom view: the device cannot tell the free space (MEP) |
| `<no device>` | Header line: the pane shows no device |
| `absent`, `no media`, `error` | Header line: state of the device |
