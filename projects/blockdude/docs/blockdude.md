# SHARP PC-1600 "Block Dude" [(by spellbound)]{.by}

Puzzle game with 11 levels

![The game: Block Dude carries a block](images/game.png)

Lead Block Dude to the door of each level. He walks, climbs one step at a time and carries
blocks. Put the blocks where they become steps, and think ahead: a block in the wrong place can
close the way. Then give up and start the level again.

Original game by Brandon Sterner (Detached Solutions), after Block-Man 1 by Soleau Software. The
level layouts are not covered by the MIT License of this program.

| | |
|---|---|
| Start | `BLOAD"__:BLOCKDUD.BIN"`, from any device, `COM1:` too. The game starts at once |
| Start again | `CALL &C0C5` |
| Needs | nothing |

> **IMPORTANT**
>
> `BLOAD` and `CALL` can overwrite a BASIC program in memory. Save it first.

## 1 Rules

- Block Dude walks left and right. A key of the other direction turns him first.
- He climbs onto a wall or a block one cell high, if there is room above him and above it.
- He falls down until he stands on something.
- SPACE in front of a block picks it up, if there is room above the block and above him. He
  carries it on his head and goes only where it fits.
- SPACE with a block puts it down in front of him; it falls until it lands. There must be room in
  front of his head.
- On the door the level is done.

## 2 Screens and keys

::: {.shots}
![Level select: the level as a small map](images/select.png)

![Zoom-out: the whole width of the level](images/zoom.png)
:::

### Title

| Key | Function |
|-----|----------|
| any key | To the level select |
| BREAK | End, back to BASIC |

### Level select

The level as a small map, its number on the left. Only unlocked levels can be selected.

| Key | Function |
|-----|----------|
| 4, 6, Left, Right | Previous, next level |
| 8, 2, Up, Down | Scroll the map |
| SPACE, ENTER | Start the level |
| P | Enter a password, see 3 |
| BREAK | Back to the title |

### Game

| Key | Function |
|-----|----------|
| 4, 6, Left, Right | Walk or turn |
| SPACE | Pick up or put down a block |
| 1, 3 | Scroll 6 columns left, right |
| 8, 2, Up, Down | Scroll one line up, down |
| 5 | Centre the view on Block Dude |
| MODE | Zoom-out |
| BREAK | Give up, back to the title |

The view follows Block Dude only as far as needed. A view set with 1, 3, 8 or 2 stays as long as he
can be seen.

### Zoom-out

The whole width of the level in small tiles, the door blinks.

| Key | Function |
|-----|----------|
| 8, 2, Up, Down | Scroll 4 lines |
| MODE, BREAK | Back to the game |

## 3 Progress and passwords

A level done unlocks the next one. The game keeps the highest unlocked level as long as it stays
in memory, also after BREAK, `CALL &C0C5` again or switching off. A new `BLOAD` starts with level 1.

When a level is unlocked for the first time, the screen between the levels shows its password.
Note it down: after a new `BLOAD` it unlocks the level again.

| Key | Function |
|-----|----------|
| P | Level select: password input in the bottom line |
| A–Z | Letter, up to 5 |
| BS, CL | Delete a letter, delete all |
| ENTER | Check: a valid password unlocks and selects its level, a wrong one shows `Invalid password` |
| BREAK | Cancel |
