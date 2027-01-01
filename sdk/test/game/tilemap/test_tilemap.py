"""game/tilemap: cells of a map and its limits, tiles drawn to the screen buffer and to a ring."""

import random
import struct

import pytest

SIZE, LINES = 156, 4                        # LCD_LINE_SIZE, LCD_LINES
MARGIN = 8                                  # bytes before and behind the cells
OUTSIDE = 0xEE                              # not in CELLS
CELLS = bytes(value % 0xEE for value in random.Random(1600).randbytes(1280 - 2 * MARGIN))
AROUND = bytes([0xDD]) * MARGIN

MAPS = [(13, 11), (1, 1), (1, 255), (255, 1), (255, 4), (4, 255), (16, 16), (36, 35)]


def set_map(agent, width, height):
    """A map of random cells."""
    address = agent.address("cells")
    agent.poke(address, AROUND + CELLS[:width * height] + AROUND)
    agent.poke(agent.address("map"), struct.pack("<HBBB", address + MARGIN, width, height, OUTSIDE))


def near_limits(size):
    """Positions inside and outside, as USHORT8: -1 is 255."""
    return sorted({0, 1, size // 2, size - 1, size, size + 1, 127, 128, 254, 255} & set(range(256)))


@pytest.mark.parametrize("width,height", MAPS)
def test_read(agent, width, height):
    set_map(agent, width, height)
    for y in near_limits(height):
        for x in near_limits(width):
            expected = CELLS[y * width + x] if x < width and y < height else OUTSIDE
            assert agent.call("sdkReadTile", "BB", x, y).ret_byte == expected, (x, y)


def test_read_each_cell(agent):
    set_map(agent, 13, 11)
    cells = [agent.call("sdkReadTile", "BB", x, y).ret_byte for y in range(11) for x in range(13)]
    assert bytes(cells) == CELLS[:13 * 11]


def test_read_beside_the_map(agent):
    """One step over each side from the corners."""
    set_map(agent, 255, 4)
    for x, y in ((-1, 0), (0, -1), (255, 3), (254, 4), (-1, -1)):
        assert agent.call("sdkReadTile", "BB", x & 0xFF, y & 0xFF).ret_byte == OUTSIDE


@pytest.mark.parametrize("width,height", MAPS)
def test_set(agent, width, height):
    """Only the cell changes, outside the map nothing."""
    for y in near_limits(height):
        for x in near_limits(width):
            set_map(agent, width, height)
            agent.call("sdkSetTile", "BBB", x, y, 0xFE)
            cells = bytearray(CELLS[:width * height])
            if x < width and y < height:
                cells[y * width + x] = 0xFE
            assert agent.peek(agent.address("cells"), len(cells) + 2 * MARGIN) == AROUND + bytes(cells) + AROUND, (x, y)


def test_set_and_read(agent):
    set_map(agent, 16, 16)
    agent.call("sdkSetTile", "BBB", 3, 15, 0x42)
    assert agent.call("sdkReadTile", "BB", 3, 15).ret_byte == 0x42
    assert agent.peek(agent.address("map"), 5) == struct.pack("<HBBB", agent.address("cells") + MARGIN, 16, 16, OUTSIDE)


def test_empty_map(agent):
    set_map(agent, 0, 0)
    assert agent.call("sdkReadTile", "BB", 0, 0).ret_byte == OUTSIDE


@pytest.mark.parametrize("line,column,width", [(0, 0, 8), (3, 148, 8), (1, 77, 13), (2, 155, 1)])
def test_draw_to_the_screen(agent, line, column, width):
    picture = CELLS[:width]
    agent.set_buf(picture + bytes([0xFF]))
    agent.call("SDK_DRAW_TILE", "BBB", line, column, width)
    expected = bytearray(SIZE * LINES)
    start = line * SIZE + column
    expected[start:start + width] = picture
    assert agent.peek(agent.address("screen"), SIZE * LINES) == bytes(expected)


@pytest.mark.parametrize("column", [0, 120, 248])
def test_draw_to_a_ring(agent, column):
    """The last tile ends with the ring, the byte behind it stays."""
    agent.set_buf(CELLS[:8] + bytes([0xFF]))
    agent.call("drawToRing", "BBB", 0, column, 8)
    expected = bytearray(257)
    expected[column:column + 8] = CELLS[:8]
    assert agent.peek(agent.address("cells"), 257) == bytes(expected)
