# SHARP PC-1600 "Kuiper Belt" [(by spellbound)]{.by}

Space shooter in 5 stages

::: {.shots}
![The title picture](images/title.png)

![At Haumea: stones, an ice and a saucer](images/game.png)
:::

Fly your ship through the Kuiper belt, from Neptune out to Eris. Turn, thrust and shoot your way through drifting
asteroids, watch how stone, ice and iron behave, and look out for saucers and hunters.
What leaves the screen comes back on the other side.

| | |
|---|---|
| Start | `BLOAD"__:KUIPER.BIN"`, from any device, `COM1:` too. The game starts at once |
| Start again | `CALL &C0C5` |
| Needs | nothing. Optional: gamepad on a MEP r4, see 5 |

> **IMPORTANT**
>
> `BLOAD` and `CALL` can overwrite a BASIC program in memory. Save it first.

## 1 Screens and keys

::: {.shots}
![Start screen: stage and highest score](images/select.png)

![After a stage: score, ships and the next stage](images/stage.png)
:::

| Key | Start screen | Game | After a stage, end of a game |
|-----|--------------|------|------------------------------|
| 4, 6 | Choose among the stages reached | Turn left, right | |
| Left, Right | As 4, 6 | | |
| 8 | | Thrust in the direction of the nose | |
| SPACE | | Shoot, one shot for each press | |
| ENTER | Start the game | | Go on |
| BREAK | End, back to BASIC | Give up, back to the start screen | Back to the start screen |
| P | | Pause | |
| S | Sound off, on | Sound off, on | |

A tap on 4 or 6 turns a little, for aiming, a held key turns fast. After the last stage BREAK skips the flight out of the
belt.

Any key leads on from the title picture and from a pause. Only BREAK leads back: from the title picture to BASIC, from a pause
to the start screen.

After a stage, at the end of a game and in a pause, keys and buttons have no effect for the first second. This way rapid fire
does not skip the screen.

After `BEEP OFF` in BASIC the game starts without sound, S switches it on.

## 2 Rules {.newpage}

- A game starts with 3 ships and score 0. The score is at the top left, the spare ships at the top right.
- Each stage has 3 waves of asteroids. When all asteroids of a wave are gone, the next one drifts in from the side.
- An asteroid, a shot or an enemy costs a ship. The asteroids stay, and a new ship appears in the middle. It blinks and is
  safe for 3 seconds, but can already fly and shoot.
- A stage without a lost ship gives one more, up to 5. The screen after the stage shows it apart: `3+1`.
- After Eris the ship is through the belt. Each ship left gives points, and the game goes on at Neptune with the
  same score and ships.

The game keeps the stages reached and the highest score as long as it stays in memory, also after BREAK, `CALL &C0C5`
again or switching off. A new `BLOAD` starts with Neptune.

| Score | Points |
|-------|--------|
| Stone: big, middle, small | 20, 50, 100 |
| Ice, each splinter | 50, 100 |
| Iron | 150 |
| Saucer | 200 |
| Hunter | 300 |
| Ship left after Eris | 1000 |

## 3 Asteroids and enemies

| Object | What it does |
|--------|--------------|
| ![](images/stone.png) Stone | A big one breaks into two middle ones, each of them into two small ones |
| ![](images/ice.png) Ice | Shatters at the first hit into four fast splinters |
| ![](images/iron.png) Iron | Takes three hits. The first two push it away and leave cracks. No pieces |
| ![](images/saucer.png) Saucer | Crosses the screen and shoots |
| ![](images/hunter.png) Hunter | Always flies towards the ship and shoots |

Asteroids do not harm saucers and hunters. Their shots cannot be shot down, only evaded. The two never come at the same
time, and they do not have to be shot to finish a wave.

## 4 Tips

- The ship slows down by itself. To stop sooner, turn it around and thrust.
- Shots and asteroids come back on the other side of the screen, too. Look there before you fly over the edge.
- Shoot ice from a distance, the splinters are fast.
- Hits push an iron away from you. It comes back on the other side, and faster.
- A hunter is slower than the ship and overshoots.
- Do not rest while a new ship blinks: shoot a hunter nearby or fly away from it in this time.

## 5 Gamepad {.newpage}

With a MEP r4 module from software version 7.1 on, the game can be played with a gamepad, e.g. a
PlayStation DS4 controller over Bluetooth. How to pair it is described in the MEP r4 manual. The keys
work as well. Switch the module on before you start the game, the controller can come later.

Buttons are named by their position, as in the MEP r4 manual: the South button is Cross on a DS4, A on
an Xbox controller and the button of a one-button joystick, the East button is Circle or B, the TL and
TR buttons are the shoulder buttons L1 and R1 or LB and RB. The Options button is called Menu on an Xbox
controller and START in the MEP r4 manual. Directions are the D-pad or the left stick.

| Gamepad | Start screen | Game | After a stage, end of a game |
|---------|--------------|------|------------------------------|
| Left, right | Choose the stage | Turn | |
| Up | | Thrust | |
| South button, TR button | Start the game | Shoot | Go on |
| East button, TL button | End | Thrust | Back to the start screen |
| Options button | End | Give up, back to the start screen | Back to the start screen |

The Options button always does the same as BREAK. In the title picture and in a pause the East, TL and Options buttons lead back,
every other button goes on. The directions have no effect there.

Pause and sound are only on the keys. A joystick with one button, e.g. the Atari CX40+ Wireless, is enough to start, to play
and to go on: up gives thrust, the button shoots.
