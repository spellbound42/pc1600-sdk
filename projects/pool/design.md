# SOLO POOL – design

## Goal

A quiet game of skill on one screen, in C with the SDK: one player, one table, five balls to put away with as few
shots as possible. It explains itself, without knowledge of billiards and its rules, and it runs smoothly.

## Terms

- **White ball:** the one the player shoots. The other five are full, all alike.
- **Shot:** from the push until all balls rest.
- **Game:** from a new table until all five full balls are down.

## Course

1. A new table: the white ball at the left, the five balls at the right as a wedge that points to it.
2. The player aims, sets the strength and shoots. The balls roll until all of them rest. Then the next shot.
3. A full ball that falls into a pocket is gone.
4. When the last one is down, the game is over. It ends with music and a word: `Record` or `Done`.

## Rules

- Each shot counts one.
- If the white ball falls, that costs one more shot. It comes back to its place at the left, or beside it if a ball lies
  there. If it falls after the last full ball, that costs nothing.
- It does not matter what the white ball hits, or if it hits anything.
- The fewest shots for a table are the best value. The first table cleared always sets it, then only a better one.
- Shots are counted up to 99.

There are no colours, no numbers, no order of the balls and no fouls. Marks on the balls were tried: at 5 dots they are
only a messy lump. 8 balls were tried as well, but they ran less smoothly.

## Table

- 119 x 32 dots with the cushions. The panel with the shots, the best value and the strength is at the right.
- The balls are round, 5 dots wide. The white one is a ring.
- Six pockets, black: four corners and the middle of the long sides. A ball falls if it reaches the cushion at most
  4 dots beside a corner or 2 dots beside the middle. From the other end of the table 4 to 6 steps of the aim hit a corner,
  with 3 dots only 2 or 3.
- A ball that falls is seen for a moment, smaller.

## Movement

- 16 frames per second, up to 8 dots per frame. While a ball could hit another one, a frame has up to 8 steps, so hardly a
  grazing hit is lost.
- Two balls exchange their speeds along the line between their centres, at the place where they touch. The direction is true to
  about 1 degree.
- The cushion takes 1/8 of the speed towards it.
- The cloth takes 1/64 of the speed per frame, in proportion, so a slow ball keeps its direction. Below 3/16 dot per frame
  it stops.
- There is no spin: after a straight hit the white ball stops at once and the other one takes all its speed.

## Aim

- A dotted line leads from the white ball to the cushion. It goes on behind the first ball it meets, and shows neither
  the place of the hit nor where the balls go then: finding that is the game. A picture of the white ball at the place of the
  hit was tried and only confused.
- 1024 directions. A tap turns by one, a third of a degree. A held key turns faster in two stages, up to 90 degrees per
  second.
- 8 strengths. The first one rolls half the length of the table, each further one about half a length more.
- Direction and strength stay for the next shot. A new table begins with a straight shot of strength 4.

## Controls

| Where | Function | Key | Gamepad |
|---|---|---|---|
| table | aim | 4, 6 | left, right |
| | strength | 8, 2 | up, down |
| | shoot | SPACE | South, R1 |
| | new table. On a new table, before the first shot: end | BREAK | Start |
| | sound off / on | S | |
| after the end of a game | new table | ENTER | South, R1 |
| | end | BREAK | Start, East, L1 |
| | sound off / on | S | |
| title picture | to the table | any key | any other button, not the directions |
| | end | BREAK | Start, East, L1 |

SPACE only shoots, ENTER only goes on, Start is BREAK everywhere, as in the other games. A joystick with one button is
enough to play and to go on.

After the end the keys count when the music is over, and only if they are pressed anew: what is held from the game does not
skip the result. Until then the game is not over: BREAK gives a new table. There is no further delay, as the balls
have rolled out since the last shot.

A new table appears when the key is up again: a held BREAK would end the program at once.

## Screens

1. The title picture, once after loading. It comes in the screen buffer, so it costs no memory of its own.
2. The table. There is no menu and no other page: nothing has to be chosen. After the end `ENTER` stands in place of the
   strength.

The best value lasts as long as the program is in memory, also after BREAK, another `CALL` and switching off. Loading the
program again starts without one.

## Sound

- A click when two balls hit each other, not if they only touch gently. 3 ms: a longer one costs smoothness.
- A plop for a ball that falls, a buzz for the white one. They go before a click.
- A fanfare for a record, only its last two notes else. The game stands still for it.
- S switches the sound, on is confirmed by a plop. A BEEP OFF set in BASIC holds in the game too, and at the end BASIC gets its
  setting back.

## Memory

No RAM extension is needed. The data stays below the work area of the floppy drive CE-1600F, so the game also runs with
the drive connected. The tests check the limit.
