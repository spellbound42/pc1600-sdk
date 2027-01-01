# engine2d: how the engine works

`engine2d` is an engine for realtime games in 2D. It is more a framework than a library: the game describes in tables what
there is and what can touch what, the engine runs the main loop and calls the game where something has a meaning.

This document explains the ideas, the order of things and the limits. The exact description of each table and function is
in the headers, [`engine.h`](../include/engine2d/engine.h) and one for each building block.

## 1. Is it for my game?

The engine is for realtime games on a field, of which the screen shows a part, in which a few small things move on
their own and act on each other when they touch.

| | Examples | Why |
|---|---|---|
| Made for it | asteroids, space invaders, frogger, billiards | Things move freely, contacts decide the game |
| Possible, with more code of your own | side scroller, maze, pinball | Ground, walls and slanting edges are not objects. The game draws them and tests them itself |
| Outside | board and puzzle games, turns, views in perspective, large worlds | No steady pace, no free movement, or a field of more than about 200 dots |

For a game outside, the layer [`game`](game.md) offers sprites, tile maps, scroll rings and the pace of the frames without an
engine.

## 2. The idea

A game usually asks in its main loop: has a shot hit a rock? Here it says once, in a table, that shots can hit rocks, and
which function to call then:

```c
enum { SHIP, ROCKS, SHOTS };                        // index in gameGroups
static Object ship, rocks[8], shots[4];
const Group gameGroups[] = {{&ship, 1}, {rocks, 8}, {shots, 4}, {NULL, 0}};

static const Breakable rockBreak = {.points = 50};
static const ObjectType rockType = {
    .dots = rockDots, .width = 8, .height = 8, .strips = 1,     // look
    .edge = sdkWrapObject,                                      // at the edge: back on the other side
    .info = &rockBreak                                          // when it breaks: 50 points
};

const Contact gameContacts[] = {
    {SHOTS, ROCKS, sdkBreakBoth},                   // ready-made: a building block
    {SHIP,  ROCKS, loseShip},                       // special: a function of the game
    {NO_GROUP}
};
```

Nothing here says when to test, move or draw. Three parts work together:

```
      game                            core                          meaning

  tables: types,       reads      runs the frames,      calls     functions of the game
  gameGroups,       ---------->   moves, draws,      ---------->  or
  gameContacts                    finds contacts                  building blocks
```

- **The core** (`engine.h`) knows mechanics only: objects exist, move, are drawn, touch each other, and time passes. It
  does not know points, lives or explosions.
- **Building blocks** are ready-made meaning, such as `sdkBreakBoth`. The game names them in its tables or calls them.
- **The game** supplies the tables, and functions for all that is special.

The core knows no meaning because each one would restrict the games it is for. If it removed whatever is hit, a rock that
needs three hits would have to work around it. So it only says that two objects touch.

What the engine calls by name carries the prefix `game`: `gameGroups`, `gameContacts`, `gameDraw`, `gameUpdate`. The
linker connects them, so a game must define all four, also a `gameContacts` that holds nothing but `{NO_GROUP}`.

## 3. A frame

`sdkRunEngine2D(ticks)` repeats this until the end. A tick is 1/64 s, so 4 ticks make 16 frames per second.

| | Step | Your code |
|---|---|---|
| 1 | The picture | `gameDraw`: background, `sdkDrawObjects`, output with `sdkLoadLcd` |
| 2 | Sound and controls until the frame is over | – |
| 3 | BREAK ends the run | – |
| 4 | The acts: what objects do by themselves | `act` of each type, every so many frames |
| 5 | The rules of the whole game | `gameUpdate`, `FALSE` ends the run |
| 6 | The objects move: first the life, then the way, then the edge of the field | `end` and `edge` of the type |
| 7 | The contacts, in the order of the table | `touch` of the contact |

Within a step the groups come in the order of `gameGroups`, and the objects in the order of their places. Later groups are
drawn over earlier ones.

What follows from the order:

- The first picture shows what the program has set up before the run. Nothing has moved yet.
- `sdkControlsHeld` and `sdkControlsDown` are for `act` and `gameUpdate`. Each frame clears them before `gameDraw` and
  polls them anew.
- An object added in `act` or `gameUpdate` moves before it is drawn for the first time. One added in `touch` is drawn where
  it was put.
- A life counts down when the object moves. An object with `.life = 1` that is added in an `act` is never seen.
- A frame that takes too long is not caught up. The game becomes slower, nothing is skipped.

## 4. The terms

| Term | What it is | Whose memory |
|---|---|---|
| **Type** (`ObjectType`) | What all objects of a kind have in common: pictures, size, start speed, life, and the functions `act`, `end`, `edge` | Constant table of the game |
| **Object** (`Object`) | One thing on the field: type, place, speed, rest of its life, picture, a byte for the game. Type `NULL` = the place is free | Array of the game, 14 bytes each |
| **Group** (`Group`) | Objects that play the same role, such as all shots. It may hold different types. Its size is the most there can be at a time | Constant table `gameGroups` |
| **Contact** (`Contact`) | Two groups and a function: called for each pair that touches | Constant table `gameContacts` |
| **Field** | Where the objects live. As large as the screen at first | `sdkFieldWidth`, `sdkFieldHeight` |
| **Camera** | The part of the field that the screen shows | `sdkCameraX`, `sdkCameraY` |
| **Screen buffer** | The picture until it goes to the LCD, see [game.md](game.md#3-how-they-work-together) | Array of the game |

**There is no allocation.** `sdkAddObject` takes a free place of a group. If there is none, it returns `NULL` and the game
goes on without the object. An object is removed with `type = NULL`, at any time and in any function.

**A change of state is a change of type.** A ship that cannot be hit for its first seconds is a type of its own, with
`OBJECT_SAFE`, a `life`, and an `end` that turns it into the normal ship with `sdkChangeObjectType`. That needs no variable
and no question in the loop.

**Places and speeds are in 1/256 dots**, so slow and slanting movements are possible. `DOTS(n)` makes them from dots, `DOT_X`
and `DOT_Y` read the dot of an object.

## 5. The building blocks

A block uses the core as a game does. The core never knows a block, so a game links only those it uses. There are three
ways to use one:

| The block is | Block | What it does |
|---|---|---|
| named in a table | [`breakable`](../include/engine2d/breakable.h) | Objects break when touched: points, sound, pieces |
| | [`edges`](../include/engine2d/edges.h) | An object that leaves the field comes back on the other side |
| called in `gameUpdate` | [`spawning`](../include/engine2d/spawning.h) | Objects appear by a timetable |
| | [`bouncing`](../include/engine2d/bouncing.h) | Round objects bounce off each other and off the edges of an area, also fast ones |
| called in an `act` | [`motion`](../include/engine2d/motion.h) | Thrust, gravity and friction. Tells if a group is at rest |

Look for what you need in this order: a field of a table, a building block, a function of your own.

A block may take over a part of the mechanics. `bouncing` moves its objects in small steps, so their types carry
`OBJECT_SELF_MOVING` and the core leaves the way to it. Pictures, life and contacts stay with the core.

## 6. The engine and your code

These fragments go on with the ship, the rocks and the shots of [section 2](#2-the-idea). `main` prepares everything and
starts the engine:

```c
void main(void) {
    sdkStartTicks();                        // the clock of the frames
    sdkStartControls(keys);                 // from now on the engine polls the keys and the gamepad, if there is one
    sdkResetEngine2D();                     // no objects, field and camera as the screen
    sdkResetSpawning();                     // the building block that gameUpdate uses
    lives = 3;
    sdkAddObject(SHIP, &shipType, DOTS(74), DOTS(12));      // before the run: in the first picture

    sdkRunEngine2D(4);                      // 4 ticks per frame = 16 frames per second. Returns when the game is over

    if (!lives) {                           // else it was BREAK
        ...
    }
    sdkStopTicks();
}
```

`keys` is a table of the game: which key works which control. The keyboard is enough, a gamepad is an extra, see
[input.md](input.md#poll-controls).

During the run the engine calls `gameDraw` for the picture. The picture belongs to the game, the objects are one part of it:

```c
static BYTE screen[LCD_LINES][LCD_LINE_SIZE];

void gameDraw(void) {
    memset(screen, 0, sizeof screen);       // or copy a background
    ...                                     // what is to lie behind the objects
    sdkDrawObjects(&screen[0][0]);
    ...                                     // what is to lie in front of them, such as the score
    sdkLoadLcd(&screen[0][0], LCD_ALL_LINES);
}
```

A contact is reported to the function of the table. It does only what follows for the two objects:

```c
static void loseShip(Object *aShip, Object *aRock) {
    aShip->type = NULL;
    aRock->type = NULL;
}
```

`gameUpdate` holds the rules that belong to no single object. In the next frame it finds that the ship is gone:

```c
BOOL gameUpdate(void) {
    sdkSpawnObjects(spawns);                // a building block that is called once per frame
    if (!ship.type) {
        if (!--lives) {
            return FALSE;                   // sdkRunEngine2D returns to main
        }
        sdkAddObject(SHIP, &shipType, DOTS(74), DOTS(12));
    }
    if (sdkIsGroupEmpty(ROCKS)) {
        ...                                 // the next wave
    }
    return TRUE;
}
```

So the parts do not call each other, they meet in the objects: the contact removes the ship, `gameUpdate` sees the free
place, `gameDraw` shows what is there. No part has to know when the others run.

A pause or a page of text within `gameUpdate` stops the frames. Afterwards call `sdkStartControls` and `sdkStartFrame`, so
that the engine goes on with fresh controls and a new frame.

## 7. Limits and costs

### Limits

- **Field:** its size plus twice the largest object is at most 256 dots in each direction, because places wrap at 256.
- **Contacts** are tested between the rectangles of the types, width x height, not dot by dot, and only between two different
  groups. For contacts within a group there is `bouncing`.
- **Fast objects jump.** Contacts are tested once per frame, at the place the object has reached. One that moves further
  per frame than both sizes together can pass another unseen.
- **The edge** is reported when the object has left the field completely. For one that turns while it is visible use
  `bouncing` or an `act`.
- **Pictures add their dots**, the background shines through. If an object has to cover the background, `gameDraw` draws it
  with a masked sprite, and its `image` is `NO_IMAGE`.
- **One `info` per type.** Only one block or the game can use it. For a value per object there is `data`.
- **Tables are constant.** Another level is other content of the objects, or another table for `spawning`, not another
  `gameContacts`.

### Costs

Measured in the emulator, rounded:

| Per frame | Time |
|---|---|
| Clear the screen buffer and write it to the LCD | 18 ms |
| Draw an object of 8 x 8 dots | 1.3 ms |
| Draw an object of 16 x 16 dots | 3.7 ms |
| Move an object | 0.35 ms |
| Test a pair of a contact | 0.3 ms, 0.6 ms if they touch, plus your function |
| A free place in a group of a contact | 0.05 ms |

The times to draw are a mean, they depend on the height within the text line.

A frame of 4 ticks has 62 ms. After the screen, the sound and the controls about 40 ms are left, for example for 12 small
objects (20 ms) and 30 pairs (10 ms).

**Pairs grow fastest:** 10 shots against 10 rocks are 100 tests, or 30 ms. Keep groups small, leave out contacts that have no
meaning in the game, and give what cannot be hit `OBJECT_SAFE`.

A game with nothing but the core, sprites and output to the LCD takes about 3 KB.

## 8. Extending the engine

Take a game of another kind, go through it on paper, and ask at each point where it gets stuck:

| Finding | Place |
|---|---|
| It cannot be done, or the core is in the way | Core |
| It can be done, but is laborious, and several games need it | Building block |
| It can be done and is special | The game |

Only a change of the core makes more games possible. A block makes more of them describable instead of programmed.

Rules for the core:

- Mechanics only. What an event means is a function that a table of the game names.
- It knows no block, not even in a condition.

Rules for a building block:

- It uses the core as a game does: public functions, tables, the fields of an object.
- It has a header of its own that includes `engine.h`, with a short example at the top.
- What it needs to know comes in a constant table, in which what is left out is 0. A table given as a parameter is better
  than `info`, because a type has only one `info`.
- If it keeps a state, it says so in the header, and has a function that resets it.
- What it cannot decide, it asks the game: a function pointer in the table, `NULL` = nothing.

The rules for all code of the SDK, such as names, guards and tests, are in the [README of the SDK](../README.md).
