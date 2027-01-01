# SHARP PC-1600 "Solo Pool" [(by spellbound)]{.by}

Pool game for one player

::: {.shots}
![The title picture](images/title.png)

![A new table](images/table.png)
:::

Put all five balls into the pockets with as few shots as possible. Aim, choose the strength, shoot, and watch where the balls
roll. You play against your own best value.

| | |
|---|---|
| Start | `BLOAD"__:POOL.BIN"`, from any device, `COM1:` too. The game starts at once |
| Start again | `CALL &C0C5` |
| Needs | nothing. Optional: gamepad on a MEP r4, see 4 |

> **IMPORTANT**
>
> `BLOAD` and `CALL` can overwrite a BASIC program in memory. Save it first.

## 1 Screen and keys

::: {.shots}
![Three balls are left, the line shows the aim](images/aim.png)

![The table is cleared, with a new record](images/record.png)
:::

At the right are the shots of this game, your best value and, as an upright bar, the strength of the next shot.

| Key | Game | After the end of a game |
|-----|------|-------------------------|
| 4, 6 | Aim: turn the dotted line left, right. A tap turns a little, a held key turns fast | |
| 8, 2 | More, less strength, in 8 steps | |
| SPACE | Shoot | |
| ENTER | | New table |
| BREAK | New table. On a new table, before the first shot: end, back to BASIC | End, back to BASIC |
| S | Sound off, on | Sound off, on |

Any key leads from the title picture to the table, only BREAK ends the program there. The end of a game is reached when the
music is over.

You can shoot again when all balls rest.

After `BEEP OFF` in BASIC the game starts without sound, S switches it on.

## 2 Rules {.newpage}

- The white ball is yours. The five black ones have to go into the six pockets: in the corners and in the middle of the
  long sides.
- Each shot counts one. It does not matter which ball you hit, or if you hit any.
- If the white ball falls into a pocket, that costs one more shot. It comes back at the left.
- When the last black ball is down, the game is over. With fewer shots than ever before, a record is set.

The game keeps your best value as long as it stays in memory, also after BREAK, `CALL &C0C5` again or switching off. A new
`BLOAD` starts without one.

## 3 Tips

- The line shows the way of the middle of the white ball. A ball that is hit rolls away from the place where the white one
  touches it: hit it on its right side, and it goes to the left.
- Strength 1 rolls half the length of the table, each further step about half a length more.
- Turn quickly with a held key first, then aim by tapping. Over a long distance one tap decides.
- Do not always shoot hard: with a soft shot you know where the white ball stops, and that is where the next shot begins.
- The balls come back from the cushion at a slightly flatter angle.
- Hit straight on, a black ball takes all the speed and the white one stops at once. So it does not follow into the pocket.
  Hit at the side, both roll on.

## 4 Gamepad

With a MEP r4 module from software version 7.1 on, the game can be played with a gamepad, e.g. a
PlayStation DS4 controller over Bluetooth. How to pair it is described in the MEP r4 manual. The keys
work as well. Switch the module on before you start the game, the controller can come later.

Buttons are named by their position, as in the MEP r4 manual: the South button is Cross on a DS4, A on
an Xbox controller and the button of a one-button joystick, the East button is Circle or B, the TL and
TR buttons are the shoulder buttons L1 and R1 or LB and RB. The Options button is called Menu on an Xbox
controller and START in the MEP r4 manual. Directions are the D-pad or the left stick.

| Gamepad | Game | After the end of a game |
|---------|------|-------------------------|
| Left, right | Aim | |
| Up, down | More, less strength | |
| South button, TR button | Shoot | New table |
| East button, TL button | | End |
| Options button | New table. On a new table, before the first shot: end | End |

The Options button always does the same as BREAK. In the title picture the East, TL and Options buttons end the program, every
other button leads to the table. The directions have no effect there.

The sound toggle is only on the keys. A joystick with one button, e.g. the Atari CX40+ Wireless, is enough to play and to go
on.
