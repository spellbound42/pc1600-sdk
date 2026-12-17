"""Fixtures and helpers of the BLOCKDUD suite.

Run in this folder after make: python3 -m pytest -n auto
"""

import re
from pathlib import Path

import pytest

pytest_plugins = ["calcu_testkit"]

PROJECT = Path(__file__).resolve().parents[1]
BINARY = PROJECT / "BLOCKDUD.BIN"
MAP = PROJECT / "build/BLOCKDUD.map"
START = 0xC0C5
CPU = "SC7852"
CODE_LIMIT = 0xF000         # code and data end below the system RAM

# Tiles as in tiles.c: empty, wall, door, block, player right, player left
TILES = [[0x00] * 6,
         [0xEE, 0xE0, 0xEE, 0xEE, 0x0E, 0xEE],
         [0xFE, 0x99, 0x81, 0x81, 0x81, 0xFE],
         [0xFF, 0x81, 0x81, 0x81, 0x81, 0xFF],
         [0xAE, 0x93, 0x73, 0x97, 0xAA, 0x02],
         [0x02, 0xAA, 0x97, 0x73, 0x93, 0xAE]]
# Zoom tiles as in tiles.c, one nibble per dot column
ZOOM_TILES = [[0x0, 0x0, 0x0, 0x0], [0xF, 0xD, 0x7, 0xF], [0xF, 0xF, 0xF, 0xF],
              [0xF, 0x9, 0x9, 0xF], [0x0, 0xF, 0x7, 0xA], [0xA, 0x7, 0xF, 0x0]]
CELLS = {".": 0, "@": 0, "+": 0, "#": 1, "&": 1, ">": 2, "'": 3}
EMPTY, DOOR, BLOCK, PLAYER_RIGHT, PLAYER_LEFT = 0, 2, 3, 4, 5


def passwords():
    """The level passwords, decoded from password.c: index = level, 0-based (index 0 has none)."""
    source = (PROJECT / "password.c").read_text()
    code = re.search(r'code\[\] = "([A-Z]{26})"', source)[1]
    table = source[source.index("passwords[]"):]
    table = re.findall(r'^\s+"([A-Z]+)",', table[:table.index("};")], re.M)
    return [None] + ["".join(chr(ord("A") + code.index(c)) for c in entry) for entry in table]


def symbol(name):
    """Address of a global symbol in the link map."""
    match = re.search(rf"^\s+([0-9A-F]{{8}})\s+{name}\s", MAP.read_text(), re.M)
    return int(match[1], 16)


def layout_error():
    """Text of a memory layout error, or None. The linker places _HOME, _GSINIT and _GSFINAL
    behind _CODE, so all of them must end below DATA_LOC."""
    areas = {}
    for line in MAP.read_text().splitlines():
        match = re.match(r"^(_\w+)\s+([0-9A-F]{8})\s+([0-9A-F]{8}) =", line)
        if match and int(match[3], 16):
            start = int(match[2], 16)
            areas[match[1]] = (start, start + int(match[3], 16))
    data_start, data_end = areas.pop("_DATA")
    data_end = max(data_end, areas.pop("_INITIALIZED", (0, 0))[1])
    code_end = max(end for start, end in areas.values())
    if code_end > data_start:
        return f"code ends at &{code_end:04X}, above DATA_LOC &{data_start:04X}"
    if data_end > CODE_LIMIT:
        return f"data ends at &{data_end:04X}, above &{CODE_LIMIT:04X}"
    return None


def pytest_sessionstart(session):
    sources = [*PROJECT.glob("*.c"), *PROJECT.glob("*.h"), *PROJECT.glob("levels/*.txt"),
               PROJECT / "packlevels.py", PROJECT / "Makefile"]
    if not BINARY.exists() or any(s.stat().st_mtime > BINARY.stat().st_mtime for s in sources):
        pytest.exit(f"{BINARY.name} is missing or older than its sources: run make in projects/blockdude", 1)
    error = layout_error()
    if error:
        pytest.exit(f"{BINARY.name} memory layout: {error}. Adjust DATA_LOC in the Makefile", 1)


class Level:
    """A level file: cells, player start and the view the game opens with."""

    def __init__(self, number):
        self.rows = [list(row) for row in (PROJECT / f"levels/level{number:02d}.txt").read_text().splitlines()]
        self.width, self.height = len(self.rows[0]), len(self.rows)
        self.player = next((row.index("@"), y) for y, row in enumerate(self.rows) if "@" in row)
        occupied = [x for x in range(self.width) if any(CELLS[row[x]] for row in self.rows)]
        count = occupied[-1] - occupied[0] + 1
        px, py = self.player
        view_y = max(0, min(py - 2, self.height - 4))
        if count > 26:
            view_x = max(0, min(px - 13, self.width - 26))
        else:
            view_x = occupied[0] - (26 - count) // 2
        self.view = (view_x, view_y)

    def tile(self, x, y, player, tile, carrying):
        if (x, y) == player:
            return tile
        if carrying and (x, y) == (player[0], player[1] - 1):
            return BLOCK
        return CELLS[self.rows[y][x]] if 0 <= x < self.width and 0 <= y < self.height else EMPTY

    def dots(self, view=None, player=None, tile=PLAYER_LEFT, carrying=False):
        """32 rows of 156 dots as the game draws the level. Default: the start."""
        view_x, view_y = view or self.view
        player = player or self.player
        dots = [[0] * 156 for _ in range(32)]
        for ty in range(4):
            for tx in range(26):
                code = self.tile(view_x + tx, view_y + ty, player, tile, carrying)
                for column, byte in enumerate(TILES[code]):
                    for bit in range(8):
                        dots[ty * 8 + bit][tx * 6 + column] = byte >> bit & 1
        return dots

    def zoom_top(self, player=None):
        """Top map line of the zoom when it opens."""
        return max(0, min((player or self.player)[1] - 4, self.height - 8))

    def zoom_dots(self, top=None, door=True, player=None, tile=PLAYER_LEFT, carrying=False):
        """32 rows of 156 dots of the zoom-out: the map centred, door shown or not."""
        top = self.zoom_top(player) if top is None else top
        player = player or self.player
        left = -((39 - self.width) // 2)
        dots = [[0] * 156 for _ in range(32)]
        for zy in range(8):
            for zx in range(39):
                code = self.tile(left + zx, top + zy, player, tile, carrying)
                if code == DOOR and not door:
                    code = EMPTY
                for column, nibble in enumerate(ZOOM_TILES[code]):
                    for bit in range(4):
                        dots[zy * 4 + bit][zx * 4 + column] = nibble >> bit & 1
        return dots


def lcd_dots(machine):
    return [[int(dot) for dot in row] for row in machine.display()["rows"]]


def keys(machine, names):
    """Presses the keys one after the other, each released before the next."""
    for name in names.split():
        machine.key(name).wait(0.2)
    return machine.wait(0.5)


def keys_timed(machine, names, seconds=0.3):
    """As keys, but each key followed by a fixed time instead of the wait until the machine has
    settled: in the zoom and the level select the blinking door redraws so often that the machine
    never settles."""
    for name in names.split():
        machine.command(f"key {name}").wait(seconds)
    return machine


def start(machine, level_count=None):
    """Loads BLOCKDUD and starts it: the title. level_count: fewer levels, the last one ends the
    game sooner."""
    machine.key("mode").type("NEW0").key("mode").wait(1)
    machine.load(BINARY)
    if level_count:
        machine.poke(CPU, "memory", symbol("_levelCount"), bytes([level_count]))
    return call(machine)


def call(machine):
    """Starts BLOCKDUD as loaded: the title."""
    return machine.type(f"CALL &{START:04X}").wait(2)


def screen(machine):
    """The four LCD lines as text, trailing blanks removed."""
    return [line.rstrip() for line in machine.lcd]


@pytest.fixture
def title(make_machine):
    """A PC-1600 with BLOCKDUD started: the title."""
    return start(make_machine(model="PC-1600"))


@pytest.fixture
def game(title):
    """BLOCKDUD in level 1: from the title through the level select."""
    return keys(keys_timed(title, "space"), "space")
