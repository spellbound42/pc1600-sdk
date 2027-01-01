# SHARP PC-1600 "Block Dude" [(by spellbound)]{.by}

Puzzle game with 15 levels

![The game: Block Dude carries a block](images/game.png)

Lead Block Dude to the door of each level. He walks, climbs one step at a time and carries
blocks. Put the blocks where they become steps, and think ahead: a block in the wrong place can
close the way. Then give up and start the level again.

Original game by Brandon Sterner (Detached Solutions), after Block-Man 1 by Soleau Software.

| | |
|---|---|
| Start | `BLOAD"__:BLOCKDUD.BIN"`, from any device, `COM1:` too. The game starts at once |
| Start again | `CALL &C0C5` |
| Needs | nothing. Optional: gamepad on a MEP r4, see 4 |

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

- **Title:** any key leads to the level select, only BREAK ends the program, back to BASIC.
- **Level select:** the level as a small map, its number on the left. Only unlocked levels can be selected.
- **Game:** the view follows Block Dude only as far as needed. A view set with 1, 3, 8 or 2 stays as long as he can be seen.
- **Zoom-out:** the whole width of the level in small tiles, the door blinks.
- **Between the levels:** the screen shows the next level. After the last level ENTER and BREAK lead to the level select.

| Key | Level select | Game | Zoom-out | Between the levels |
|-----|--------------|------|----------|--------------------|
| 4, 6, Left, Right | Previous, next level | Walk or turn | | |
| 8, 2, Up, Down | Scroll the map | Scroll one line up, down | Scroll 4 lines | |
| 1, 3 | | Scroll 6 columns left, right (wide levels only) | | |
| 5 | | Centre the view on Block Dude | | |
| SPACE | | Pick up or put down a block | | |
| MODE | | Zoom-out | Back to the game | |
| ENTER | Start the level | | | Next level |
| BREAK | Back to the title | Give up, back to the level select | Back to the game | Back to the level select |
| P | Enter a password, see 3 | | | |

## 3 Progress and passwords

A level done unlocks the next one. The game keeps the highest unlocked level as long as it stays
in memory, also after BREAK, `CALL &C0C5` again or switching off. A new `BLOAD` starts with level 1.

When a level is unlocked for the first time, the screen between the levels shows its password.
Note it down: after a new `BLOAD` it unlocks the level again.

P in the level select opens the password input in the bottom line. Type up to 5 letters, BS deletes one, CL all of them. ENTER
checks: a valid password unlocks and selects its level, a wrong one shows `Invalid password`. BREAK cancels.

## 4 Gamepad {.newpage}

With a MEP r4 module from software version 7.1 on, the game can be played with a gamepad, e.g. a
PlayStation DS4 controller over Bluetooth. How to pair it is described in the MEP r4 manual. The keys
work as well. Switch the module on before you start the game, the controller can come later.

Buttons are named by their position, as in the MEP r4 manual: the South button is Cross on a DS4, A on
an Xbox controller and the button of a one-button joystick, the East button is Circle or B, the TL and
TR buttons are the shoulder buttons L1 and R1 or LB and RB, the North button is Triangle or Y. The Options
button is called Menu on an Xbox controller and START in the MEP r4 manual. Directions are the D-pad or the
left stick.

| Gamepad | Level select | Game | Zoom-out | Between the levels |
|---------|--------------|------|----------|--------------------|
| Left, right | Previous, next level | Walk or turn | | |
| Up, down | Scroll the map | Scroll one line up, down | Scroll 4 lines | |
| South button, TR button | Start the level | Pick up or put down a block | | Next level |
| East button, TL button | Back to the title | Zoom-out | Back to the game | Back to the level select |
| North button | | Centre the view on Block Dude | | |
| Options button | Back to the title | Give up, back to the level select | Back to the game | Back to the level select |

The Options button always does the same as BREAK. On the title the East, TL and Options buttons end the program, every other
button leads to the level select. The directions have no effect there.

In the game a held direction repeats, so Block Dude walks on. A held key of the PC-1600 does not repeat.

Scrolling left and right and the passwords are only on the keys of the PC-1600. A joystick with one button, e.g. the Atari CX40+
Wireless, is enough to solve the levels and to go on.
