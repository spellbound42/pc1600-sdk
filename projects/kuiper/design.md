# KUIPER BELT – design

## Goal

A realtime arcade game on one screen, in C with the SDK: a ship crosses the Kuiper belt from Neptune out
to Eris, clears its way through drifting asteroids and has to deal with two kinds of enemies. The journey has
an end, the score makes it worth another one.

## Terms

- **Stage:** the space around one place of the journey, 3 waves.
- **Wave:** a set of asteroids that appears at once. It ends when all asteroids are gone.
- **Game:** starts at a stage with 3 ships and score 0 and goes on until the ships are lost. After the last
  stage it goes on with the first one, just as hard.
- **Asteroid:** stone, ice or iron. **Enemy:** saucer or hunter.

## The journey

| Stage | Distance from the sun | New | Speed of new asteroids |
|---|---|---|---|
| 1 Neptune | 30 AU | saucer, in the last wave | 1/2 dot per frame |
| 2 Pluto | 39 AU | ice, the saucer aims | 1/2 |
| 3 Haumea | 43 AU | a saucer in each wave, it aims exactly, two stones, the hunter in the last wave | 5/8 |
| 4 Makemake | 45 AU | iron, the saucer shoots twice | 5/8 |
| 5 Eris | 68 AU | a hunter in each wave, the saucer shoots up to three times | 3/4 |

The distances are the mean ones, rounded. A new kind of asteroid comes almost alone at first.

### Waves

| Stage | Wave 1 | Wave 2 | Wave 3 |
|---|---|---|---|
| 1 Neptune | 1 stone | 1 stone | 1 stone, saucer |
| 2 Pluto | 1 ice | 1 ice, saucer | 1 stone, 1 ice, saucer |
| 3 Haumea | 1 stone, saucer | 1 stone, 1 ice, saucer | 2 stones, both |
| 4 Makemake | 2 iron, saucer | 1 stone, 2 iron, both | 1 stone, 1 ice, 2 iron, both |
| 5 Eris | 1 stone, hunter | 1 stone, 2 iron, both | 1 stone, 1 ice, 3 iron, both |

Stones are big ones. There is room for 12 asteroids at a time. A wave needs room for all its pieces: 4 for a big
stone, 4 for an ice, 1 for an iron.

The first stage is easy on purpose: one big stone at a time is enough to learn the ship, also from a place in the middle.
From the second one on the aimed shots force the player to move. Speeds and waves were tuned by
playing on the device.

### Course

- The asteroids of a wave appear at the left or right edge, whichever is further from the ship.
- After a wave there is about a second of rest, without a text or a key.
- After a stage a page shows the score, the ships and the next place. All enemies and shots are gone then.
- A lost ship does not start the wave again: the asteroids stay, and a new ship appears in the middle. It
  blinks and is safe for 3 seconds. It can already fly and shoot then, which is the time to get rid of a hunter nearby.
- After the last wave of Eris the ship is through the belt: the final scene.

## Asteroids

Each kind has its own look, so it is recognized at once.

| Kind | Look | Behaviour |
|---|---|---|
| Stone | outline with spots | A big one breaks into 2 middle ones, each of them into 2 small ones |
| Ice | angular outline, empty | The first hit shatters it into 4 small, fast splinters. Better not from close by |
| Iron | solid black | Takes 3 hits. The first two push it in the direction of the shot. No pieces |

Pieces of stone and ice drift mostly sideways: they rise and sink with half a dot per frame at most. The screen is only 32
dots high and its edges are connected, so a steep piece would come back from the other side every two seconds, too fast
to keep the overview. Iron keeps the way it was pushed.

A ship that touches an asteroid is lost. Stone and ice break as from a shot, iron stays.

## Enemies

| Kind | Look | Behaviour |
|---|---|---|
| Saucer | flying saucer | Crosses the screen from the left or the right, at any height at which all of it is seen, and shoots, see below. Asteroids do not harm it |
| Hunter | small cross, 5 x 5 dots | Accelerates towards the ship all the time and shoots, see below. At most half as fast as the ship, in all stages alike. It has momentum, so it overshoots and has to turn back. Asteroids do not harm it |

So the saucer passes by, and the hunter stays until it is shot, hits the ship or the stage ends. When asteroids
stopped it, the small pieces of a wave half done broke nearly every hunter before it reached the ship.

- Never two enemies at a time: while a hunter is there, neither a saucer nor the next hunter comes. A hunter first
  appears about 9 seconds into a wave.
- At most two of each kind in a wave. Who leaves an asteroid over to collect points from enemies gains nothing.
- An enemy does not hold up the end of a wave. It stays into the next one of the same stage.

There is no boss: the last wave has all kinds of asteroids and both enemies, one after the other.

### Shots of the enemies

They cannot be shot down, only evaded. They fly to where the ship is at the moment of the shot, so a push to the side
is enough. The first one comes 0.75 seconds after the enemy appears. They reach 84 dots, over half the screen.

The hunter shoots every 3 seconds as long as it lives, in 16 directions. Without shots it was too easy: it comes
straight at the ship from afar and was shot down before it was a danger.

The saucer changes with the stages:

| Stage | Aim | Shots in one flight |
|---|---|---|
| 1 Neptune | at random | up to 5 |
| 2 Pluto | at the ship, in 16 directions | 1 |
| 3 Haumea | at the ship, in 32 directions | 1 |
| 4 Makemake | same | 2 |
| 5 Eris | same | up to 3 |

With 16 directions a shot often passes a ship that rests, with 32 it mostly hits. Up to Haumea there is no
second shot: it would catch the ship while it still drifts away from the first.

## Ships

- The ship has 32 headings. With 16 a small stone further than 30 dots away often lay between two of them.
- A tap turns it by one heading, a held key by two per frame.
- Only the 5 x 5 dots in its middle are hit, not the whole 7 x 7. The ship is a slim triangle, and with all of them more
  than half of the shots that hit did not touch it in the picture. The very tips do not count.
- A stage in which no ship was hit gives one more, up to 5. A wave gives none. The page after the stage shows it apart:
  `3+1`. With one for each stage a lost ship per stage cost nothing, and a game hardly ended.
- Points give no ships.

## Score

| Event | Points |
|---|---|
| Stone: big, middle, small | 20, 50, 100 |
| Ice, each splinter | 50, 100 |
| Iron, with the third hit | 150 |
| Saucer | 200 |
| Hunter | 300 |
| Ship left at the end of each journey | 1000 |

The score is at the left end of the top line, the spare ships at its right end.

The score stops at 65535.

The highest score is kept as one number without a name. It also counts for a game that ends with BREAK.

## Controls

| Where | Function | Key | Gamepad |
|---|---|---|---|
| game | turn | 4 / 6 | left / right |
| | thrust | 8 | up, TL, East |
| | shoot | SPACE | TR, South |
| | back to the start page | BREAK | Start |
| | pause | P | |
| | sound off / on | S | |
| flight out of the belt | on to the page | BREAK | Start |
| | sound off / on | S | |
| start page | choose the stage | 4 / 6, cursor left / right | left / right |
| | start the game at that stage | ENTER | TR, South |
| | end | BREAK | Start, TL, East |
| | sound off / on | S | |
| page after a stage or a game | go on, after a game to the start page | ENTER | TR, South |
| | back to the start page | BREAK | Start, TL, East |
| pause | go on | any key | any other button, not the directions |
| | back to the start page | BREAK | Start, TL, East |
| title picture | go on | any key | any other button, not the directions |
| | end | BREAK | Start, TL, East |

In the game TR and South are the action, TL and East the second action. On all other screens they go on and back.
Start is BREAK everywhere and never goes on.
TL / TR = L1 / R1 on a DS4, South = cross, East = circle.

On a page after the game and in the pause the player may still be shooting or thrusting. So keys and buttons
have no effect there for the first second, and what is held counts only when it is pressed anew. The game reads the ports &92
and &96, the second one for Start.

The right hand flies on the number pad, the left one shoots with SPACE. ENTER was tried for it and dropped: it lies right
beside the number pad, so the hands are too close to each other.

## Screens

1. The title picture, once after loading. It comes in the screen buffer, so it costs no memory of its own.
2. The start page. The stages reached can be chosen, the highest one is set at first.

   ```
   |       KUIPER BELT        |   reversed
   |Stage:<> Neptune 30 AU    |
   |Best 12340   Start:ENTER  |
   |Pause:P Mute:S End:BREAK  |
   ```

3. The game, and after each stage a page:

   ```
   |        Stage done        |   reversed
   |Score  2840   Ships 3+1   |
   |Next: Pluto 39 AU         |
   |Press ENTER               |
   ```

4. After the last ship GAME OVER with the stage, the score and the highest score. A new record is announced.
5. After the last stage the final scene, the only dark picture: the ship flies from the sun past the five places and
   out of the screen. The engine plays it with the pictures of the game, so it takes little memory. Then a fanfare,
   and a page with the score, the ships and a new record if it is one. ENTER goes on with Neptune, BREAK leads to
   the start page.

The stage reached and the highest score last as long as the program is in memory, also after BREAK, another `CALL`
and switching off. Loading the program again starts at Neptune with 0.

## Sound

Short effects that do not stop the game. Without sound it keeps its timing. A BEEP OFF set in BASIC holds in the
game too, and at the end BASIC gets its setting back.

## Memory

No RAM extension is needed. This has priority over further content. The data stays below the work area of the
floppy drive CE-1600F, so the game also runs with the drive connected. The tests check the limit.

## Random numbers

They start with the moment of the key that starts the game, so no two games are alike.
