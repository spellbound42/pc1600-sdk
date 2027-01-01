# MOON ROVER – design

## Goal

A side scroller for the wide, flat LCD of the PC-1600, in C with the SDK: a rover drives from moon
station to moon station, jumps over craters and rocks, and shoots at drifters that drop bombs.
An original game of its genre, with its own name, graphics, levels and sounds.

## Terms

- **Level:** one drive from a station to the next one.
- **Stage:** 4 levels. **Checkpoint:** the station at the end of a stage, after level 4, 8 and 12.
- **Game:** starts with 3 rovers and score 0 and goes on from level to level until the rovers are lost.
- **Drifter:** an enemy in the sky. Its look tells what it does.

## Course of a level

1. The rover drives out of the station. The station drives it, the keys do not count yet.
2. The level starts when the station is behind the rover.
3. At the end the next station comes into view and takes over again: the rover cannot crash any more
   and drives in.
4. A screen shows the score, the rovers and the next level.

A crash costs a rover. The drive goes on at the same place: the ground there is filled, the sky is
empty. After the last rover the game is over. The next game starts at a checkpoint, with 3 rovers and
score 0. The last checkpoint before the level just lost is set.

## Rovers

- From level 5 on each level without a crash gives one more rover, up to 5.
- A checkpoint fills up to 3 rovers. Without that, a new game from there would be better than going on.
  Who has more keeps them, so a drive through several stages pays.
- The screen after the station shows new rovers apart: `2+1`, for a level without a crash as well as at a
  checkpoint.

## Controls

| Where | Function | Key | Gamepad |
|---|---|---|---|
| drive | brake / accelerate, in the air: jets | 4 / 6 | left / right |
| | jump | 8 | up, TL, East |
| | shoot forward and up at once, also held | SPACE | TR, South |
| | back to the choice of the level | BREAK | Start |
| | pause | P | |
| | sound off / on | S | |
| choice of the level | choose the checkpoint | 4 / 6, cursor left / right | left / right |
| | start the game at that level | ENTER | TR, South |
| | end | BREAK | Start, TL, East |
| | sound off / on | S | |
| screen after a drive | go on | ENTER | TR, South |
| | back to the choice of the level | BREAK | Start, TL, East |
| pause | go on | any key | any other button, not the directions |
| | back to the choice of the level | BREAK | Start, TL, East |
| title picture | go on | any key | any other button, not the directions |
| | end | BREAK | Start, TL, East |

In the drive TR and South are the action, TL and East the second action. On all other screens they go on and back, so the
stick and one button (South) are enough for the whole game, as with a one-button joystick that reports as a gamepad.
Start is BREAK everywhere and never goes on.

On a screen after a drive and in a pause the player may still be shooting or jumping. So keys and buttons
have no effect there for the first second. What is held when a screen comes counts only when it is pressed anew, and the button that
started a drive or ended a pause does not shoot before it was up.

Keys and gamepad work at the same time. Buttons are named by their position as in the MEP r4 manual:
South = cross on a DS4, East = circle, TL / TR = L1 / R1.

The gamepad comes through a MEP r4 module from its software 7.1 on. Port `&92` gives all that is needed to play, a set
bit is a button down: b0 left, b1 right, b2 up, b3 down, b4 TL, b5 TR, b6 South, b7 East. Left and
right are never set together, the D-pad has priority over the left stick. Start is on port `&96`, each poll reads both.
The SDK looks once at the start for a MEP r4 with gamepad support, see `util/gamepad`.

## Screens

1. The title picture, once after loading. The screen buffer of the game is loaded with it, so it costs
   no memory of its own. The first drive draws over it.
2. The choice of the level: level 1 and the levels after the checkpoints reached. The highest one is set
   at the start.
3. The drive, and after each station a screen with the score, the rovers and the next level. A checkpoint
   has its own heading and plays the last two notes of the fanfare.
4. After the last station the congratulations with the score, the rovers left and a fanfare of BEEPs:
   G C E G, E G.

The highest checkpoint reached lasts as long as the program is in memory, also after BREAK and another `CALL`.
Loading the program again starts at level 1.

## Movement

- 10 frames per second. The ground always moves 4 dots per frame: the LCD smears, and a constant
  speed is the easiest to read. So a level always takes the same time, and time is no part of the score.
- The rover moves on the screen instead, between columns 30 and 88, and stays where it is without a key.
- A jump takes 16 frames. In the air the rover keeps its momentum and the jets work more slowly than
  the wheels, so accelerating makes a jump longer.
- The jump key counts in the air only just before the landing, so no jumps are stored up.
- Each of the three wheels falls into a crater.

## Obstacles

- **Crater:** 8 to 60 dots. Up to 48 can be jumped from every place on the screen. From 56 on a jump
  needs the jets, and room to run ahead: at the right limit of the rover it fails.
- **Rock:** 8 to 40 dots. Each shot takes 8 dots off. 40 needs the jets too, or shots.
- **Rock with a hard core:** the last 16 dots are a dot higher, patterned, and not worn by shots. Wear
  down the soft part, then jump over the core. 48 dots are hardly possible without shots.
- **Crater with a core right behind it:** one jump for both, from level 12 on.
- **Core, crater, wide rock:** the core takes the shots, and the rock of 48 or 56 dots is too wide for
  a jump. The ground between crater and rock is just enough to land, shoot at once and jump. From
  level 12 on.
- **Group:** obstacles so close together that the ground between them has to be hit.

## Drifters

At most 2 at the same time, 3 from level 14 on. They fly at a constant speed. Shots go straight up, so
a drifter is only in danger above the rover: what it does has to happen before that. Bombs can be
shot, and go on falling when their drifter is shot.

Each kind has its own look and one nasty habit, so it can be learned.

| Kind | Look | Behaviour |
|---|---|---|
| Saucer | flying saucer | one bomb from ahead: brake. If the rover is too far back to brake, the bomb falls on its front end: jump over it |
| Crab | body with legs | comes from behind and drops two bombs before it is above the rover: on its place, then ahead of it. Accelerate past both, or brake and get below the crab |
| Hunter | narrow and pointed | as the saucer, but twice as fast |
| Miner | thick and round | its mine blows a crater of 16 dots into the ground ahead of the rover, if there are 48 dots of free ground on both sides |

## Score

| Event | Points |
|---|---|
| Drifter shot | 100 |
| Crater or rock jumped | 50 |
| Rock shot away | 20 |
| Level without a crash | 500 |
| Rover left after the last level | 1000 |

The score is at the right end of the top line, the spare rovers at its left end. Drifters pass
behind the score, and the spare rovers are hidden while one is there.

## Levels

A level is a fixed list in `levels.c`: free ground, then a crater, a rock or a drifter. A drifter is
placed like an obstacle and appears at the edge of the screen, so the list also sets how many come and how
close together. A level takes 45 to 75 seconds without a crash, the last one 85.

Every level rises: it starts with single, easy obstacles, goes on with wider ones and groups, and
ends with its hardest one.

There are 16 levels of rising difficulty. The first ones introduce one element each.

| Level | Content |
|---|---|
| 1 | craters, groups, at last one for the jets |
| 2 | rocks, groups, hard cores: alone, then with a soft part that gets longer |
| 3 | wide craters, several for the jets, also in groups |
| 4 | saucers, at last two at the same time |
| 5 | craters and rocks, at last a crater right in front of a core |
| 6 | craters and saucers |
| 7 | hunters, craters and rocks |
| 8 | rocks and crabs |
| 9 | miners, saucers and rocks |
| 10 | everything so far |
| 11 | a rest: groups of craters with a steady beat |
| 12 | hunter and saucer in pairs |
| 13 | hard cores in tight groups and next to craters |
| 14 | wide craters under bombs, at last in pairs, hardly one without the jets, up to 3 drifters |
| 15 | crabs from behind, miners from ahead, hunters in between: up to 3 drifters at the same time |
| 16 | all hell breaks loose: everything, up to 3 drifters at the same time |

## Station

One picture for start and end, drawn in `station.txt` and packed by `packstation.py` during the build.

## Sound

Short effects through the buzzer, cut into pieces that fit into the free time of a frame, so the game
never stops for them. Only the crash plays in one go. Falling bombs and hit rocks are silent on
purpose.

Without sound the game keeps its timing: the effects are played with BEEP OFF. A BEEP OFF set in BASIC
holds in the game too, and at the end BASIC gets its setting back.

## Memory

The game needs a RAM module of 16 KB or more in slot 1. The code lies in the module from `&80C5` on, the data
in the internal RAM from `&C0C5` on.

The data stays below the work area of the floppy drive CE-1600F, so the game also runs with
the drive connected. The limit is in the `Makefile`, and the tests check it.
