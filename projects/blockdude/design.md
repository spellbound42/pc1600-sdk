# Block Dude – design

## Goal

A port of the puzzle game Block Dude (original by Brandon Sterner) to the PC-1600, in C with the
SDK. Rules, levels and tiles follow the original as closely as possible. Changes are listed in
"Differences from the original".

## Game rules

The player moves in a map of cells: empty, wall, door (exit) and block. A cell is **passable** if
it is empty or the door. The player faces left or right and can carry one block; a carried block
is not part of the map and is drawn one cell above the player. Cells outside the map count as wall.

Each pass of the game loop:

1. **Fall:** if the cell below the player is passable, the player moves one cell down and the pass
   ends without reading a key. Falling goes on pass by pass, as fast as the screen is redrawn.
2. Otherwise one key is read:
   - **Left / right:** if the player faces that way, a forward move follows, else the player only
     turns.
   - **Forward:** target = (x+dir, y).
     - Target passable → walk.
     - Else **climb**, if (x+dir, y−1) and (x, y−1) are passable; target = (x+dir, y−1).
     - When carrying, the cell above the target must be passable too, otherwise nothing happens.
   - **Pick up** (not carrying): (x, y−1) empty, (x+dir, y) a block, (x+dir, y−1) empty → the
     block leaves the map.
   - **Put down** (carrying): (x+dir, y−1) empty → the block drops from there to the first cell
     that is not empty and is written into the map. The door stops it too.
   - **Give up:** back to the level select.
   - **Manual scroll:** see "Scrolling".
3. **Goal:** the player on the door ends the level; the next level is unlocked, a screen tells
   so, and ENTER starts it.

Pick up and put down need empty cells: there the door counts as blocked.

After the last level the congratulations screen follows.

## Scrolling

**Automatic**, after every move of the player and after picking up a block, then a redraw. The
view works as a hysteresis: it stays as it is as long as the player can be seen, also when the
player stands at the edge of the screen.

- Vertical, only as far as needed: the player in the screen, and a carried block too (then the
  player in line 1 at the top); a falling player at most in line 2, so the landing can be seen.
  Not beyond the map edges.
- Horizontal, wide maps only: walking outwards in the margin of 4 columns (screen columns 0–4 or
  21–25) moves the view one column per step, as long as the view is not at the map edge. A player
  outside the screen after a manual scroll is brought to its edge.

A map whose occupied columns fit into 26 is centred on them and does not scroll horizontally.

**Initial view:** vertically the player in screen line 2; horizontally a narrow map centred, a
wide map with the player as close to the middle as possible. Both limited by the map edges.

**Manual:** keys 1 / 3 move the view 6 columns, only on maps that scroll horizontally; 8 / 2
(▲ / ▼) move it 1 line. The view may go one empty column or line beyond the map edge, no
further: origin x −1 … max(−1, w−25), y −1 … max(−1, h−3). The view stays when the player moves on; the automatic rules start from it.

**Centre:** key 5 sets the view by the rule of the initial view, from the player's position.

## Levels

15 levels, one text file each in `levels/`, one character per cell:

| Char | Cell |
|------|------|
| `.` | empty |
| `#` | wall |
| `>` | door |
| `'` | block |
| `@` | player start (empty cell) |
| `+` | empty (no further meaning) |
| `&` | wall (no further meaning) |

The width is a multiple of 4. The build packs the maps into C data, 2 bits per cell, 4 cells per
byte, first cell in b7..b6. Largest map: 28 × 19 cells.

| Level | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|-------|---|---|---|---|---|---|---|---|---|----|----|----|----|----|----|
| W×H | 24×7 | 24×11 | 24×10 | 24×16 | 24×14 | 24×13 | 24×14 | 28×17 | 24×16 | 28×19 | 20×18 | 28×19 | 28×19 | 28×19 | 28×19 |
| occupied columns | 20 | 22 | 19 | 24 | 22 | 21 | 24 | 27 | 20 | 27 | 20 | 25 | 27 | 25 | 28 |

The width is padded with empty columns; occupied columns are those holding a wall, block or door.
Levels 8, 10, 13 and 15 are wider than the view and scroll horizontally, all others do not.

From the start, no level lets the player reach the map edge.

## Display

The LCD has 156 × 32 dots.

**Game view:** 6 × 8 tiles, 26 × 4 cells, one tile per character cell. Tile bytes are dot
columns, b0 = top:

```
wall    door    block   player L  player R
......  .####.  ######  ..###.    .###..
#.####  #....#  #....#  ######    ######
#.####  #....#  #....#  ..#..#    #..#..
#.####  ##...#  #....#  .#...#    #...#.
......  ##...#  #....#  ..###.    .###..
####.#  #....#  #....#  .#.#.#    #.#.#.
####.#  #....#  #....#  ...#..    ..#...
####.#  ######  ######  .##.##    ##.##.
```

Empty is 6 × `&00`. Cells outside the map are drawn empty.

**Zoom-out:** 4 × 4 tiles, 39 × 8 cells. Every map fits horizontally and is centred. Vertically it
opens centred on the player and scrolls in steps of 4 lines, stopping at the map edges (19 lines:
top lines 0, 4, 8, 11).

```
wall  door  block player R  player L
####  ####  ####  .##.      .##.
#.##  ####  #..#  .###      ###.
####  ####  #..#  .##.      .##.
##.#  ####  ####  .#.#      #.#.
```

The door blinks in the zoom-out and the level select only, 400 ms on, 400 ms off. The game view
is not marked in the zoom-out.

## Unlocked levels and passwords

The highest unlocked level is kept in the code area of the program, not in its data: it survives
a new `CALL` and switching off, as long as the program stays in memory. A new load starts with
level 1 again. The program never writes a file, as it can be loaded from any device, COM1: too.

Every level but the first has a password of 4 or 5 letters A–Z. It is shown when its level is
unlocked for the first time. In the level select, P opens the input in line 3:
`Password: ` with the letters typed and `_`. A valid password unlocks its level, if it is higher
than the highest unlocked one, and selects it. A wrong one shows "Invalid password" for 1 s.
The code holds the passwords encoded by a fixed permutation of the alphabet only; this document
does not list them.

## Controls

| Mode | Function | Keys | Gamepad |
|------|----------|------|---------|
| Game | walk / turn | 4 / 6, ◀ / ▶ | left / right |
| Game | pick up / put down | SPACE | South, TR |
| Game | manual scroll | 1 / 3 / 8 / 2, ▲ / ▼ | up / down |
| Game | centre the view | 5 | North |
| Game | zoom-out | MODE | TL, East |
| Game | give up, back to the level select | BREAK | Start |
| Zoom-out | scroll 4 lines | 8 / 2, ▲ / ▼ | up / down |
| Zoom-out | back to the game | MODE or BREAK (BREAK does not give up) | Start, TL, East |
| Zoom-out | other keys | ignored | ignored |
| Title | to level select | any key except BREAK | any other button, not the directions |
| Title | quit | BREAK | Start, TL, East |
| Level select | select level | 4 / 6, ◀ / ▶ | left / right |
| Level select | scroll 4 lines | 8 / 2, ▲ / ▼ | up / down |
| Level select | start | ENTER | South, TR |
| Level select | password input | P | – |
| Level select | back to title | BREAK | Start, TL, East |
| Password input | letter / delete one / delete all | A–Z / BS / CL | – |
| Password input | check / cancel | ENTER / BREAK | – |
| Level done | next level | ENTER | South, TR |
| Level done | back to the level select, the next level stays unlocked | BREAK | Start, TL, East |
| Congratulations | back to the level select | ENTER, BREAK | Start, South, TR, TL, East |

After a level no other key and no direction goes on: a quick press for one more step would skip the password. What is held
when a page appears counts only when it is pressed anew. In a level South and TR are the action, as SPACE, TL and East the
second action, as MODE. On all other screens they go on and back, as ENTER and BREAK.
Start is BREAK everywhere and never goes on.

One action per key press, no auto-repeat. Where the door blinks, the wait for a key or button ends after
the blink time (`sdkWaitInput` on the 1/64 s ticks of the SDK).

**Gamepad:** it comes through a MEP r4 module from its software 7.1 on. The SDK looks for the module once
at the start, see `util/gamepad`. Keys and gamepad work at the same time. Directions are the D-pad and the
left stick, the buttons are named by their position as in the MEP r4 manual. A stick and one button, South,
are enough to play all levels. In the game a held direction repeats its step: the first time after
20 ticks (0.31 s), then every 10 ticks (0.16 s). In the zoom-out and the level select it does not repeat.
Two functions are only on the keys: the password needs letters, and left and right walk, so no direction is free to
scroll sideways. The zoom-out shows the whole width instead.

## Screens

Title:

```
+--------------------------+
|     Block Dude 1600      |
| Orig. by Brandon Sterner |
|    Port by spellbound    |
|      Press any key       |
+--------------------------+
```

Level select: the level in zoom-out tiles, the same view the zoom-out opens with in the game. The
left 2 characters show "Lv" in line 0 and the level number (2 digits) in line 1; the left margin
of the map is at least 12 dots, so the text never covers the map. Only unlocked levels can be
selected. 8 / 2 and ▲ / ▼ scroll the preview as in the zoom-out, the door blinks. The level select
opens at the highest unlocked level.

Game: the map only, no level number.

Level done, after each level but the last. The password line shows only when the next level is
unlocked just now, else the line is empty:

```
+--------------------------+
|      Level 1 done!       |
|      Enter Level 2       |
|      Password: XXXX      |
|       Press ENTER        |
+--------------------------+
```

Congratulations:

```
+--------------------------+
|                          |
|     CONGRATULATIONS!     |
| You completed all levels |
|       Press ENTER        |
+--------------------------+
```

## Differences from the original

- View of 26 × 4 cells instead of 24 × 6. The view follows as a hysteresis instead of fixed
  trigger lines, and a manually set view stays instead of coming back to the old one.
- New zoom-out (MODE) with its own tiles and the blinking door.
- New: cursor keys for walking, the manual scroll, the zoom-out and the level select.
- New: gamepad on a MEP r4.
- New screen flow: title → level select with preview, a screen after each level; no level
  number in the game.
- Manual scroll has limits at the map edges and moves 1 line instead of 2. The step of 6 columns
  is kept. Key 5 centres the view instead of scrolling up.
- Cells outside the map count as wall. Play does not change, as no level lets the player reach
  the edge.
- After the last level ENTER leads back to the level select, and the highest unlocked level is limited
  to the last level.
- New: passwords for the levels, and the highest unlocked level is kept while the program stays
  in memory.
- No pause.

## Drawing

Layers:

1. Line output of the SDK: `sdkLoadLcd` writes text lines of 156 dot columns directly to the LCD
   drivers, following the ROM's display start line.
2. Tile renderer for 6 × 8 and 4 × 4 tiles into a screen buffer of 4 × 156 bytes with dirty
   lines; only changed lines are written.
3. Game: packed maps, rules, view, screens.

Time for a full screen of 26 × 4 tiles, measured on the PC-1600:

| Method | Time |
|--------|------|
| `PRTGPTN`, one ROM call per dot column | 700 ms |
| `LOADLCD`, one ROM call per text line | 36 ms |
| direct line output | 25 ms |
| rendering the tiles into the buffer | 33 ms |

Direct line output is used. A full redraw takes about 58 ms; rendering costs as much as output,
so optimisation starts there.
