"""game/scrollring: the visible part of a ring in the screen buffer, and the pixel-perfect test against it."""

import random

import pytest

SIZE, LINES, RING = 156, 4, 256             # LCD_LINE_SIZE, LCD_LINES, SCROLL_RING_SIZE
AREA = SIZE * (LINES + 2)                   # the screen with a line before and behind it

BACKGROUND = random.Random(1600).randbytes(AREA)
COLUMNS = random.Random(1500).randbytes(RING)


def set_ring(agent, columns, first, line):
    agent.poke(agent.address("world"), bytes([0xFF]) + bytes(columns) + bytes([first, line]))


@pytest.mark.parametrize("line", range(LINES))
@pytest.mark.parametrize("first", [0, 1, 50, 99, 100, 101, 102, 200, 254, 255])
def test_draw(agent, first, line):
    """The end of the ring is reached from column 101 on. Only the line of the ring changes."""
    set_ring(agent, COLUMNS, first, line)
    agent.poke(agent.address("screen"), BACKGROUND)
    agent.call("sdkDrawScrollRing")
    expected = bytearray(BACKGROUND)
    start = SIZE * (1 + line)
    expected[start:start + SIZE] = bytes(COLUMNS[(first + x) % RING] for x in range(SIZE))
    assert agent.peek(agent.address("screen"), AREA) == bytes(expected)


@pytest.mark.parametrize("first,x,index", [
    (0, 0, 0), (200, 55, 255), (200, 56, 0), (200, 156, 100), (0, -1, 255), (255, 1, 0)])
def test_index(agent, first, x, index):
    set_ring(agent, COLUMNS, first, 0)
    agent.call("SCROLL_RING_INDEX", "h", x)
    assert agent.ret_word == index


# ── sdkIsSpriteHittingRing ─────────────────────────────────────────────

def hitting(columns, first, line, dots, x, y):
    """The answer dot by dot, for the visible dots."""
    for column, value in enumerate(dots):
        if 0 <= x + column < SIZE:
            for row in range(8):
                ring_row = y + row - 8 * line
                if value >> row & 1 and 0 <= ring_row < 8 and columns[(first + x + column) % RING] >> ring_row & 1:
                    return True
    return False


def check(agent, columns, first, line, dots, x, y, width=None):
    set_ring(agent, columns, first, line)
    agent.set_buf(bytes(dots))
    agent.call("sdkIsSpriteHittingRing", "hbB", x, y, len(dots) if width is None else width)
    return agent.ret_bool


def one(index, value=0xFF):
    """A ring with a single column."""
    columns = bytearray(RING)
    columns[index] = value
    return columns


@pytest.mark.parametrize("line", range(LINES))
@pytest.mark.parametrize("offset", range(-9, 10))
def test_hit_by_height(agent, line, offset):
    """Each dot of a column against each dot of the sprite: one meeting pair at each height."""
    y = 8 * line + offset
    for ring_row in range(8):
        for row in (0, 3, 7):
            result = check(agent, one(20, 1 << ring_row), 0, line, [1 << row], 20, y)
            assert result == (y + row == 8 * line + ring_row), (ring_row, row)


@pytest.mark.parametrize("first", [0, 90, 200, 250, 255])
def test_hit_by_column(agent, first):
    """The ring has one column at x 60 of the screen: the sprite of 5 columns meets it from x 56 to 60."""
    for x in range(54, 63):
        assert check(agent, one((first + 60) % RING), first, 2, [0xFF] * 5, x, 16) == (56 <= x <= 60), x


@pytest.mark.parametrize("first", [100, 200, 250, 254, 255])
def test_hit_across_the_end_of_the_ring(agent, first):
    """Each column of a wide sprite meets its column of the ring, before and behind the end."""
    for index in [*range(250, 256), *range(0, 6)]:
        x = (index - first) % RING
        expected = x < SIZE
        assert check(agent, one(index), first, 1, [0xFF] * SIZE, 0, 8) == expected, index


def test_no_hit_beside_the_ring(agent):
    """The bytes before and behind the columns are no part of the ring."""
    assert not check(agent, bytes(RING), 255, 1, [0xFF] * 20, 0, 8)
    assert not check(agent, bytes(RING), 250, 3, [0xFF] * 20, 0, 24)


@pytest.mark.parametrize("x,column,result", [
    (-3, -1, False), (-3, 0, True), (-3, 1, True), (-3, 2, False),          # 5 columns, cut off on the left
    (153, 152, False), (153, 155, True), (153, 156, False),                 # and on the right
    (-5, 0, False), (156, 156, False), (-4, 0, True), (155, 155, True),
    (260, 4, False), (-256, 0, False), (300, 44, False)])                   # does not wrap around the ring
def test_only_visible_columns_count(agent, x, column, result):
    for first in (0, 150):
        assert check(agent, one((first + column) % RING), first, 1, [0xFF] * 5, x, 8) == result


@pytest.mark.parametrize("y", [-128, -100, -8, 32, 40, 100, 127])
def test_no_hit_far_above_and_below(agent, y):
    for line in range(LINES):
        assert not check(agent, [0xFF] * RING, 0, line, [0xFF] * 5, 20, y)


def test_no_hit_without_width(agent):
    assert not check(agent, [0xFF] * RING, 0, 1, [0xFF] * 5, 20, 8, width=0)


def test_hit_leaves_the_ring_and_the_sprite(agent):
    check(agent, COLUMNS, 200, 1, COLUMNS[:15], 50, 5)
    assert agent.peek(agent.address("world"), RING + 3) == bytes([0xFF]) + COLUMNS + bytes([200, 1])
    assert agent.buf(15) == COLUMNS[:15]


@pytest.mark.parametrize("seed", range(4))
def test_hit_against_dots(agent, seed):
    """Random sprites and rings with few dots, also at the edges."""
    rng = random.Random(seed)
    hits = 0
    for _ in range(100):
        columns = [1 << rng.randrange(8) if rng.random() < 0.6 else 0 for _ in range(RING)]
        dots = [1 << rng.randrange(8) if rng.random() < 0.7 else 0 for _ in range(rng.randint(1, 20))]
        first, line, x = rng.randrange(RING), rng.randrange(LINES), rng.randint(-15, 160)
        y = 8 * line + rng.randint(-8, 8)
        expected = hitting(columns, first, line, dots, x, y)
        assert check(agent, columns, first, line, dots, x, y) == expected, (first, line, x, y, dots)
        hits += expected
    assert 10 < hits < 90
