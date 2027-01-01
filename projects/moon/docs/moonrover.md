# SHARP PC-1600 "Moon Rover" [(by spellbound)]{.by}

Side scroller with 16 levels

::: {.shots}
![The title picture](images/title.png)

![Jump over a crater, a rock and a saucer ahead](images/game.png)
:::

Drive your rover from moon station to moon station. Jump over craters and rocks, shoot rocks to
pieces and watch the sky: drifters come and drop bombs. The ground never stops, and every level
ends with its hardest part.

| | |
|---|---|
| Start | `BLOAD"__:MOON.BIN"`, from any device, `COM1:` too. The game starts at once |
| Start again | `CALL &80C5` |
| Needs | RAM module with at least 16 KB in S1. Optional: gamepad on a MEP r4, see 5 |

> **IMPORTANT**
>
> `BLOAD` and `CALL` can overwrite a BASIC program in memory. Save it first.

## 1 Screens and keys

::: {.shots}
![Start screen: level and checkpoint](images/select.png)

![At a station: score, rovers and the next level](images/station.png)
:::

| Key | Start screen | Game | At a station, end of a game |
|-----|--------------|------|-----------------------------|
| 4, 6 | Choose among the checkpoints reached | Brake, accelerate: the rover moves back, ahead | |
| Left, Right | As 4, 6 | | |
| 8 | | Jump | |
| SPACE | | Shoot forward and up at once, hold it for continuous fire | |
| ENTER | Start the game | | Go on |
| BREAK | End, back to BASIC | Give up, back to the start screen | Back to the start screen |
| P | | Pause | |
| S | Sound off, on | Sound off, on | |

In the air 4 and 6 work the jets, backwards and forwards. With 6 the jump gets longer. In a station the rover drives on its
own, the keys have no effect there.

Any key leads on from the title picture and from a pause. Only BREAK leads back: from the title picture to BASIC, from a pause
to the start screen.

After a drive, at the end of a game and in a pause, keys and buttons have no effect for the first second. This way rapid fire
does not skip the screen.

After `BEEP OFF` in BASIC the game starts without sound, S switches it on.

## 2 Rules {.newpage}

- A game starts with 3 rovers and score 0. The spare rovers are at the top left, the score at the top
  right.
- A crater, a rock or a bomb costs a rover. The drive goes on at the same place. After the last rover
  the game is over.
- From level 5 on each level without a crash gives one more rover, up to 5.
- After levels 4, 8 and 12 the station is a **checkpoint**. It fills up to 3 rovers, and from then on a
  game can start there.
- The screen at the station shows new rovers apart: `2+1`.

The game keeps the checkpoints as long as it stays in memory, also after BREAK, `CALL &80C5` again or
switching off. A new `BLOAD` starts with level 1.

| Score | Points |
|-------|--------|
| Drifter shot | 100 |
| Crater or rock jumped | 50 |
| Rock shot away | 20 |
| Level without a crash | 500 |
| Rover left after level 16 | 1000 |

## 3 Obstacles and drifters

- **Crater:** jump over it. The widest ones need the jets.
- **Rock:** jump over it or shoot it away, each shot takes off a piece. Some are too wide for a jump:
  shoot first.
- **Hard core:** the patterned end of some rocks. Shots do not wear it, jump over it.

| Drifter | What it does |
|---------|--------------|
| ![](images/saucer.png) Saucer | Drops a bomb from ahead. Brake, or jump over the bomb if there is no room behind you |
| ![](images/crab.png) Crab | Comes from behind and drops two bombs. Accelerate past both, or brake and get below it |
| ![](images/hunter.png) Hunter | Like the saucer, but twice as fast |
| ![](images/miner.png) Miner | Its mine blows a crater into the ground ahead of you |

Bombs can be shot, too. Shots go straight up, so they only hit what is above the rover.

## 4 Tips

- The ground always moves at the same speed. Further right does not mean faster: only a rover that moves
  ahead on the screen jumps further.
- Wide crater: stay in the left half of your range, jump, and press 6 in the air. At the right limit the jets
  have no effect.
- Do not brake right before a wide jump. The jets would have to make up for it first.
- Keep some room behind you for braking when a drifter comes.

## 5 Gamepad {.newpage}

With a MEP r4 module from software version 7.1 on, the game can be played with a gamepad, e.g. a
PlayStation DS4 controller over Bluetooth. How to pair it is described in the MEP r4 manual. The keys
work as well. Switch the module on before you start the game, the controller can come later.

Buttons are named by their position, as in the MEP r4 manual: the South button is Cross on a DS4, A on
an Xbox controller and the button of a one-button joystick, the East button is Circle or B, the TL and
TR buttons are the shoulder buttons L1 and R1 or LB and RB. The Options button is called Menu on an Xbox
controller and START in the MEP r4 manual. Directions are the D-pad or the left stick.

| Gamepad | Start screen | Game | At a station, end of a game |
|---------|--------------|------|-----------------------------|
| Left, right | Choose the checkpoint | Brake, accelerate | |
| Up | | Jump | |
| South button, TR button | Start the game | Shoot | Go on |
| East button, TL button | End | Jump | Back to the start screen |
| Options button | End | Give up, back to the start screen | Back to the start screen |

The Options button always does the same as BREAK. In the title picture and in a pause the East, TL and Options buttons lead back,
every other button goes on. The directions have no effect there.

Pause and sound are only on the keys. A joystick with one button, e.g. the Atari CX40+ Wireless, is enough to start, to play
and to go on: up jumps, the button shoots.
