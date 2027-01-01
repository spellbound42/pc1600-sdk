"""game/sprite: sprites in a screen buffer, compared with a picture made dot by dot, and bounding boxes."""

import random
import struct

import pytest

SIZE, LINES = 156, 4                        # LCD_LINE_SIZE, LCD_LINES
HEIGHT = 8 * LINES
AREA = SIZE * (LINES + 2)                   # the screen with a line before and behind it

BACKGROUND = random.Random(1600).randbytes(AREA)
DOTS = random.Random(1500).randbytes(512)
MASK = random.Random(1401).randbytes(512)   # does not cover all dots: they are drawn all the same

# name of the function -> masked, large
KINDS = {"sdkDrawSprite": (False, False), "sdkDrawMaskedSprite": (True, False),
         "sdkDrawLargeSprite": (False, True), "sdkDrawLargeMaskedSprite": (True, True)}


def expected(masked, x, y, width, strips):
    """The area after the sprite is drawn, dot by dot. The lines around the screen stay as they are."""
    area = bytearray(BACKGROUND)
    for column in range(width):
        if not 0 <= x + column < SIZE:
            continue
        for row in range(8 * strips):
            if not 0 <= y + row < HEIGHT:
                continue
            index, source = SIZE + (y + row) // 8 * SIZE + x + column, row // 8 * width + column
            bit, source_bit = 1 << (y + row) % 8, 1 << row % 8
            if masked and MASK[source] & source_bit:
                area[index] &= ~bit
            if DOTS[source] & source_bit:
                area[index] |= bit
    return bytes(area)


def draw(agent, name, x, y, width, strips=1):
    masked, large = KINDS[name]
    agent.poke(agent.address("screen"), BACKGROUND)
    agent.call(name, "hbBB", x, y, width, strips if large else 0xEE)
    assert agent.peek(agent.address("screen"), AREA) == expected(masked, x, y, width, strips), (x, y, width, strips)


@pytest.fixture
def sprites(agent):
    """Sets the sprite data for a function."""
    def load(name):
        masked, _ = KINDS[name]
        data = bytes(b for pair in zip(DOTS, MASK) for b in pair) if masked else DOTS
        agent.poke(agent.address("sprite"), data[:512])
        return agent
    return load


@pytest.mark.parametrize("y", range(-9, 34))
@pytest.mark.parametrize("name", ["sdkDrawSprite", "sdkDrawMaskedSprite"])
def test_strip_at_each_height(sprites, name, y):
    """All shifts, above and below the screen, together with the left and right edge."""
    agent = sprites(name)
    for x in (-14, -13, -12, -1, 0, 60, 143, 144, 155, 156):
        draw(agent, name, x, y, 13)


@pytest.mark.parametrize("x,width", [
    (0, 156), (0, 157), (0, 255), (-50, 255), (-99, 255), (-100, 255), (-254, 255), (-255, 255),    # wider than the screen
    (0, 1), (155, 1), (-1, 1), (156, 1), (-1, 2), (155, 2),
    (0, 0), (50, 0), (155, 0), (-1, 0), (-300, 0),                                                  # nothing to draw
    (256, 13), (300, 13), (-256, 13), (-243, 13), (32767, 13), (-32768, 13)])                       # far outside
@pytest.mark.parametrize("name", ["sdkDrawSprite", "sdkDrawMaskedSprite"])
def test_strip_widths(sprites, name, x, width):
    agent = sprites(name)
    for y in (-3, 0, 5, 24, 29):
        draw(agent, name, x, y, width)


@pytest.mark.parametrize("y", [-128, -100, -8, 32, 64, 127])
@pytest.mark.parametrize("name", ["sdkDrawSprite", "sdkDrawMaskedSprite"])
def test_strip_far_above_and_below(sprites, name, y):
    draw(sprites(name), name, 20, y, 13)


@pytest.mark.parametrize("strips", [0, 1, 2, 3, 4])
@pytest.mark.parametrize("name", ["sdkDrawLargeSprite", "sdkDrawLargeMaskedSprite"])
def test_large(sprites, name, strips):
    agent = sprites(name)
    for y in (-33, -24, -17, -5, 0, 3, 8, 13, 24, 27, 31, 32):
        for x in (-7, 40, 150):
            draw(agent, name, x, y, 15, strips)


@pytest.mark.parametrize("y", [-128, 0, 5, 127])
@pytest.mark.parametrize("name", ["sdkDrawLargeSprite", "sdkDrawLargeMaskedSprite"])
def test_large_with_many_strips(sprites, name, y):
    """More strips than the height has room for: they do not come back at the top."""
    draw(sprites(name), name, 40, y, 3, 60)


def test_dots_by_hand(agent):
    """Independent of the model above: b0 is the top dot, the mask clears."""
    lines = agent.address("screen") + SIZE
    agent.poke(lines, bytes([0xFF]) * SIZE * LINES)
    agent.poke(agent.address("sprite"), bytes([0x01, 0x0F]))
    agent.call("sdkDrawMaskedSprite", "hbB", 10, 6, 1)
    assert agent.peek(lines + 9, 3) == bytes([0xFF, 0x7F, 0xFF])            # dot 6 set, 7 cleared
    assert agent.peek(lines + SIZE + 9, 3) == bytes([0xFF, 0xFC, 0xFF])     # dots 8 and 9 cleared
    agent.poke(lines, bytes(SIZE * LINES))
    agent.poke(agent.address("sprite"), bytes([0x81]))
    agent.call("sdkDrawSprite", "hbB", 10, 1, 1)
    assert agent.peek(lines + 10)[0] == 0x02 and agent.peek(lines + SIZE + 10)[0] == 0x01


# ── sdkIsBoxOverlapping ────────────────────────────────────────────────

def overlapping(agent, box1, box2):
    """The answer, the same in both orders."""
    results = []
    for first, second in ((box1, box2), (box2, box1)):
        agent.set_buf(struct.pack("<hbBBhbBB", *first, *second))
        agent.call("sdkIsBoxOverlapping")
        results.append(agent.ret_bool)
    assert results[0] == results[1]
    return results[0]


# box 1 is x 10-22, y 5-10
@pytest.mark.parametrize("box,result", [
    ((10, 5, 13, 6), True), ((12, 6, 2, 2), True), ((0, 0, 100, 30), True),        # same, inside, around
    ((22, 5, 5, 6), True), ((23, 5, 5, 6), False),                                 # right
    ((6, 5, 5, 6), True), ((5, 5, 5, 6), False),                                   # left
    ((10, 10, 5, 6), True), ((10, 11, 5, 6), False),                               # below
    ((10, 2, 5, 4), True), ((10, 1, 5, 4), False),                                 # above
    ((22, 10, 1, 1), True), ((23, 11, 1, 1), False), ((23, 10, 1, 1), False), ((22, 11, 1, 1), False),
    ((266, 5, 13, 6), False), ((-246, 5, 13, 6), False)])                          # 256 columns away
def test_box(agent, box, result):
    assert overlapping(agent, (10, 5, 13, 6), box) == result


@pytest.mark.parametrize("box1,box2,result", [
    ((-10, -5, 11, 6), (0, 0, 4, 4), True), ((-10, -5, 10, 6), (0, 0, 4, 4), False), ((-10, -5, 11, 5), (0, 0, 4, 4), False),
    ((-200, 0, 255, 8), (54, 0, 1, 8), True), ((-200, 0, 255, 8), (55, 0, 1, 8), False),
    ((0, -128, 8, 255), (0, 126, 8, 255), True), ((0, -128, 8, 254), (0, 126, 8, 255), False),
    ((0, -128, 8, 1), (0, 127, 8, 255), False), ((0, 127, 8, 255), (0, 127, 8, 255), True),
    ((300, 0, 255, 8), (554, 0, 255, 8), True), ((300, 0, 255, 8), (555, 0, 255, 8), False),
    ((-16000, 0, 255, 8), (16000, 0, 255, 8), False)])
def test_box_limits(agent, box1, box2, result):
    assert overlapping(agent, box1, box2) == result


def test_box_against_dots(agent):
    """Random boxes: they overlap if they share a dot."""
    rng = random.Random(1600)
    count = 0
    for _ in range(150):
        boxes = [(rng.randint(-12, 12), rng.randint(-12, 12), rng.randint(1, 20), rng.randint(1, 20)) for _ in range(2)]
        (x1, y1, w1, h1), (x2, y2, w2, h2) = boxes
        shared = bool(set(range(x1, x1 + w1)) & set(range(x2, x2 + w2)) and set(range(y1, y1 + h1)) & set(range(y2, y2 + h2)))
        assert overlapping(agent, *boxes) == shared, boxes
        count += shared
    assert 30 < count < 120                 # both answers occur often
