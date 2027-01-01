# game: building blocks for games

The layer `game` holds single building blocks: sprites, scrolling backgrounds, maps of tiles and the pace of the frames.
The game keeps its main loop and calls what it needs. Nothing calls back.

This document shows which block is for what and how they work together. The exact description of each function is in the
headers.

## 1. Blocks or engine?

| The game | Take |
|---|---|
| Many small things move freely and touch each other | The engine [`engine2d`](engine2d.md). It uses the sprites and the frames of this layer itself |
| The world is the main thing: a ground that scrolls, a maze, a board | The blocks of this layer, with a main loop of your own |
| No steady pace: turns, puzzles | The blocks too, but without `frame`. Draw when something has changed, then [wait for a key or button](input.md#wait-the-next-key-or-button) |

Both can be mixed: a game on the engine may draw a scroll ring or tiles as its background in `gameDraw`.

## 2. Which block for what?

| I need | Block |
|---|---|
| A steady pace, with sound and controls in the rest of the frame | [`frame`](../include/game/frame.h) |
| A figure, the background shines through | [`sprite`](../include/game/sprite.h): `sdkDrawSprite` |
| A figure that covers the background, or stands out from it by a dark or light border | [`sprite`](../include/game/sprite.h): `sdkDrawMaskedSprite` |
| The same more than 8 dots high | `sdkDrawLargeSprite`, `sdkDrawLargeMaskedSprite` |
| A ground or hills that scroll sideways | [`scrollring`](../include/game/scrollring.h) |
| A world made of cells, such as walls, doors and floor | [`tilemap`](../include/game/tilemap.h) |

**A scroll ring** is one text line of a world with 256 columns, after the last one comes the first one again. To scroll,
the game changes the number of the first visible column, nothing is moved in memory. 156 columns are visible, the others
are the room to write what comes into view next. Hills that move slower than the ground are a second ring.

**A tile map** only knows what is where. It does not draw: the game reads a cell and draws the picture for it, where it
wants to have it. So the same map serves a view in full size and a small overview.

## 3. How they work together

All blocks meet in the **screen buffer**, an array of the game with the size of the screen. Each drawing function puts
its part into it, and `sdkLoadLcd` writes the whole picture to the LCD at the end. So the picture never
appears half finished.

Nothing below a sprite is saved. The picture is made anew from back to front:

1. The background: clear the buffer, copy a finished picture, or draw the scroll rings. A ring replaces its line, so
   that line needs no clearing
2. Tiles that lie on it
3. The figures, those in front last
4. The display of the game, such as the score

The buffer is organized as the LCD: 4 text lines of 156 bytes, a byte is a column of 8 dots, bit 0 at the top. Sprites
may lie at any dot and are cut off at the edges. Rings and tiles always fill the height of a text line.

## 4. The loop and your code

A side scroller as an example, in fragments. The game has the loop, `sdkFinishFrame` gives it the pace. It counts in
ticks of 1/64 s:

```c
sdkStartTicks();                            // the clock of the frames
sdkStartControls(keys);                     // from now on sdkFinishFrame polls the keys and the gamepad, if there is one
sdkStartFrame();
do {
    sdkClearControls();
    drawPicture();
    sdkFinishFrame(5);                      // 5 ticks per frame = 12.8 frames per second. Sound and controls until then
} while (!BREAKCHK() && moveWorld());
sdkStopTicks();
```

`keys` is a table of the game: which key works which control. The keyboard is enough, a gamepad is an extra, see
[input.md](input.md#poll-controls).

The picture, from back to front:

```c
static BYTE         screen[LCD_LINES][LCD_LINE_SIZE];
static ScrollRing   ground;                 // ground.line = 3

static void drawPicture(void) {
    memset(screen, 0, 3 * LCD_LINE_SIZE);   // lines 0-2, the ring replaces line 3
    sdkDrawScrollRing(&screen[0][0], &ground);
    sdkDrawSprite(&screen[0][0], carDots, CAR_W, 20, carY);
    ...                                     // the score
    sdkLoadLcd(&screen[0][0], LCD_ALL_LINES);
}
```

The rules read the controls, move the world and look what happened:

```c
static BOOL moveWorld(void) {
    if (sdkControlsHeld & CTL_RIGHT) {
        ground.first += 2;                  // the world scrolls by 2 dots
        ...                                 // write new columns, from SCROLL_RING_INDEX(ground, LCD_LINE_SIZE) on
    }
    ...                                     // a jump changes carY
    if (sdkIsSpriteHittingRing(&ground, carDots, CAR_W, 20, carY)) {
        return FALSE;                       // what a hit means is up to the game: here it ends
    }
    return TRUE;
}
```

After a pause or a page of text call `sdkStartControls` and `sdkStartFrame` again, as at the beginning.

## 5. Collisions

There are three ways, for three kinds of opponents. All only answer a question, none decides what follows.

| Against | Way | Exact to |
|---|---|---|
| Another figure | `sdkIsBoxOverlapping` compares two rectangles. The game chooses them: a little smaller than the picture, and a graze does not count | The rectangle |
| The ground of a scroll ring | `sdkIsSpriteHittingRing` compares the picture with the ring | The dot |
| Walls of a tile map | `sdkReadTile` tells what is in a cell | The cell |

- **Ground:** to know what is below a single point, such as a wheel, read the column of the ring:
  `ground.columns[SCROLL_RING_INDEX(ground, x)]`.
- **Walls:** ask before the move, not after it. Then nothing has to be taken back. A cell outside the map has a value of
  its own, so the border needs no test.

## 6. Limits and costs

### Limits

- **Scroll rings** move sideways only, and each fills one text line. A figure between two lines needs a test for each
  ring.
- **Tiles** are 8 dots high and are not cut off. They must lie completely in their line.
- **Tile maps** have at most 255 x 255 cells.
- **A late frame** is not caught up. The game becomes slower, nothing is skipped.
- **Not reentrant:** the drawing functions keep their state in the SDK. Do not call them from an interrupt.

### Costs

Measured in the emulator, rounded:

| | Time |
|---|---|
| Write the screen buffer to the LCD | 14 ms, a single line 3.7 ms |
| Clear the screen buffer or copy a finished picture into it | 4 ms |
| Sprite 8 x 8, 16 x 16 dots | 1 ms, 3.3 ms |
| Masked sprite 8 x 8, 16 x 16 dots | 1.5 ms, 5.3 ms |
| Scroll ring | 1.3 ms |
| Read a cell and draw its tile, 8 dots wide | 0.4 ms |
| Test a sprite of 8 columns against a ring | 0.9 ms |
| Test two rectangles | 0.2 to 0.3 ms |

The times of sprites are a mean, they depend on the height within the text line. A frame of 5 ticks has 78 ms.

- **Do not draw all tiles in each frame.** A whole screen of them takes 32 ms. Keep the finished walls in a second
  buffer of the same size, copy it at the beginning of a frame, and draw only a tile that changes into it.
- **Write only the lines that change.** `sdkLoadLcd` takes a mask of lines, and the LCD is the largest part of a simple
  frame.
