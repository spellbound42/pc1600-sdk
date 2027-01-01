"""Fixtures and helpers of the KUIPER suite.

Run in this folder after make: python3 -m pytest -n auto
"""

import re
from pathlib import Path

import pytest

pytest_plugins = ["calcu_testkit"]

PROJECT = Path(__file__).resolve().parents[1]
BINARY = PROJECT / "KUIPER.BIN"
MAP = PROJECT / "build/KUIPER.map"
LISTING = PROJECT / "build/main.lst"
START = 0xC0C5
CPU = "SC7852"
DATA_LIMIT = 0xEBD7         # the work area of the CE-1600F begins here
BANK = {"bank": 0}          # of the program: the ROM has code at the same addresses in other banks


def area(name):
    match = re.search(rf"^{name}\s+([0-9A-F]{{8}})\s+([0-9A-F]{{8}}) =", MAP.read_text(), re.M)
    return int(match[1], 16), int(match[1], 16) + int(match[2], 16)


def pytest_sessionstart(session):
    sources = [*PROJECT.glob("*.c"), *PROJECT.glob("*.h"), *PROJECT.glob("*.txt"), *PROJECT.glob("*.py"),
               PROJECT / "Makefile"]
    if not BINARY.exists() or any(s.stat().st_mtime > BINARY.stat().st_mtime for s in sources):
        pytest.exit(f"{BINARY.name} is missing or older than its sources: run make in projects/kuiper", 1)
    code_end, (data_start, data_end) = area("_GSFINAL")[1], area("_DATA")
    if code_end > data_start or data_end > DATA_LIMIT:
        pytest.exit(f"{BINARY.name} memory layout: code ends at &{code_end:04X}, data &{data_start:04X}-&{data_end:04X}", 1)


def symbols():
    """Addresses of all global symbols, and of the static ones of main.c from its listing."""
    result = {m[2]: int(m[1], 16) for m in re.finditer(r"^\s+([0-9A-F]{8})\s+_(\w+)\s", MAP.read_text(), re.M)}
    local, section = {"_DATA": {}, "_CODE": {}}, None
    for line in LISTING.read_text().splitlines():
        if ".area" in line:
            section = line.split(".area")[1].split()[0]
        match = re.search(r"^\s+([0-9A-F]{4,8})\s+\d+\s+_(\w+):", line)
        if match and section in local:
            local[section][match[2]] = int(match[1], 16)
    # main.rel comes first, so its data begins with the area
    for section, base in (("_CODE", result["main"] - local["_CODE"]["main"]), ("_DATA", area("_DATA")[0])):
        for name, offset in local[section].items():
            result.setdefault(name, base + offset)
    return result


class Thing:
    """An object of the game: type, dots of its top left corner, speed in 1/256 dots."""

    SIZE = 14

    def __init__(self, data, types):
        word = lambda n, signed=False: int.from_bytes(data[n:n + 2], "little", signed=signed)
        self.type = types.get(word(0))
        self.dx, self.dy, self.life = word(2, True), word(4, True), data[6]
        self.x, self.y, self.image = data[8], data[10], data[11]


class Game:
    """A PC-1600 with KUIPER BELT on the title. The machine stands still at the begin of a frame."""

    def __init__(self, machine):
        self.machine, self.at, self.frames = machine, symbols(), 0
        self.types = {self.at[n]: n[:-4] for n in self.at if n.endswith("Type")}
        machine.key("mode").type("NEW0").key("mode").wait(1)
        machine.load(BINARY)
        machine.type(f"CALL &{START:04X}").wait(1)

    def tap(self, *names):
        """Keys on the pages, while the machine runs."""
        for name in names:
            self.machine.key(name).wait(0.4)
        return self

    def start(self):
        """From the start page or the page after a stage into the first frame."""
        self.machine.send("pause")
        self.down("enter").frame().up("enter")
        return self

    def frame(self, count=1):
        """Runs to the output of the next picture, the seconds are in self.took."""
        for _ in range(count):
            self.frames += 1
            self.took = self.machine.run_to(CPU, self.at["sdkLoadLcd"], 3, **BANK)
        return self

    def down(self, name):
        self.machine.send(f"key-down {name}")
        return self

    def up(self, name):
        self.machine.send(f"key-up {name}")
        return self

    def title_there(self):
        """The LCD shows the title picture, dot by dot."""
        rows = (PROJECT / "title.txt").read_text().splitlines()
        lcd = self.machine.display()["rows"]
        return [[int(dot) for dot in row] for row in lcd] == [[int(dot == "#") for dot in row] for row in rows]

    def peek(self, name, count=1, offset=0):
        return self.machine.peek(CPU, "memory", self.at[name] + offset, count)

    def get(self, name):
        return self.peek(name)[0]

    @property
    def score(self):
        return int.from_bytes(self.peek("sdkScore", 2), "little")

    def put(self, name, *values, offset=0):
        self.machine.poke(CPU, "memory", self.at[name] + offset, bytes(values))
        return self

    def things(self, name, count=1):
        data = self.peek(name, count * Thing.SIZE)
        return [Thing(data[n * Thing.SIZE:][:Thing.SIZE], self.types) for n in range(count)]

    def shows(self, *texts):
        """The page holds all these texts. The heading is reversed, its blanks too."""
        text = " | ".join(self.machine.lcd).replace("\\xDB", " ")
        assert all(t in text for t in texts), text
        return self

    def is_basic(self):
        """The program has ended: BASIC calculates."""
        # not type(): it waits until the machine rests, which a running game never does. lcd runs the steps.
        self.machine.command("type PRINT 7*6").wait(1)
        return any("42" in row for row in self.machine.lcd)

    def run(self, seconds):
        """Leaves the frames, for a page."""
        self.machine.send("resume")
        self.machine.wait(seconds)
        return self

    def no_asteroids(self):
        return self.put("asteroids", *bytes(12 * Thing.SIZE))

    def next_wave(self):
        """All asteroids are gone: runs to the first frame of the next wave."""
        self.no_asteroids()
        while not self.asteroids():
            self.frame()
        return self

    def asteroids(self):
        return [t.type for t in self.things("asteroids", 12) if t.type]

    def asteroid(self, kind, x, y):
        """One resting asteroid, all others are gone."""
        return self.no_asteroids().place("asteroids", kind, x, y)

    def place(self, name, kind, x, y):
        address = self.at[kind + "Type"]
        return self.put(name, address & 0xFF, address >> 8, 0, 0, 0, 0, 0, 0, x, 0, y, 0, 1, 0)

    def dots(self):
        """The picture that is about to be written, one set of (x, y)."""
        screen = self.peek("screen", 624)
        return {(n % 156, n // 156 * 8 + bit) for n, byte in enumerate(screen) for bit in range(8) if byte >> bit & 1}


@pytest.fixture
def title(make_machine):
    return Game(make_machine())


@pytest.fixture
def page(title):
    """The start page."""
    return title.tap("space")


@pytest.fixture
def game(page):
    return page.start()


@pytest.fixture
def ship(game):
    """The ship at rest and no longer safe, one asteroid far away."""
    game.asteroid("small", 10, 26).place("ship", "ship", 74, 12)
    return game.frame()
