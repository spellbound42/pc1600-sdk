"""Fixtures and helpers of the MOON suite.

Run in this folder after make: python3 -m pytest -n auto
"""

import re
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent))

pytest_plugins = ["calcu_testkit"]

PROJECT = Path(__file__).resolve().parents[1]
BINARY = PROJECT / "MOON.BIN"
MAP = PROJECT / "build/MOON.map"
LISTING = PROJECT / "build/main.lst"
START = 0x80C5
CPU = "SC7852"
CODE_LIMIT = 0xC000         # end of the module in slot 1
DATA_LIMIT = 0xEBD7         # the work area of the CE-1600F begins here
FREE = 250                  # dots of free ground that keep() gives
SAUCER, CRAB, HUNTER, MINER = range(4)
NONE = 0xFF


def area(name):
    match = re.search(rf"^{name}\s+([0-9A-F]{{8}})\s+([0-9A-F]{{8}}) =", MAP.read_text(), re.M)
    return int(match[1], 16), int(match[1], 16) + int(match[2], 16)


def pytest_sessionstart(session):
    sources = [*PROJECT.glob("*.c"), *PROJECT.glob("*.h"), *PROJECT.glob("*.txt"), *PROJECT.glob("pack*.py"),
               PROJECT / "Makefile"]
    if not BINARY.exists() or any(s.stat().st_mtime > BINARY.stat().st_mtime for s in sources):
        pytest.exit(f"{BINARY.name} is missing or older than its sources: run make in projects/moon", 1)
    data_start, data_end = area("_DATA")
    code_end = area("_GSFINAL")[1]
    if code_end > CODE_LIMIT or data_end > DATA_LIMIT:
        pytest.exit(f"{BINARY.name} memory layout: code ends at &{code_end:04X}, limit &{CODE_LIMIT:04X}, data "
                    f"&{data_start:04X}-&{data_end:04X}, limit &{DATA_LIMIT:04X}", 1)


def variables():
    """Addresses of the variables of main.c. They are static, so the link map does not list them.
    main.rel comes first, so its data begins with the area."""
    result, inside = {}, False
    base = area("_DATA")[0]
    for line in LISTING.read_text().splitlines():
        if ".area" in line:
            inside = line.split(".area")[1].split()[0] == "_DATA"
        match = re.search(r"^\s+([0-9A-F]{4,8})\s+\d+\s+_(\w+):", line)
        if match and inside:
            result[match[2]] = base + int(match[1], 16)
    result.update(sdk_symbols())
    return result


def sdk_symbols():
    """Addresses of the functions and variables of the SDK."""
    return {match[2]: int(match[1], 16)
            for match in re.finditer(r"^\s+([0-9A-F]{8})\s+_(_?sdk\w+)\s", MAP.read_text(), re.M)}


class Moon:
    """A PC-1600 with MOON started. Keys go down and up one by one: the game never settles."""

    def __init__(self, machine, picture=False):
        self.machine = machine
        self.address = variables()
        machine.key("mode").type("NEW0").key("mode").wait(1)
        machine.load(BINARY)
        self.call()
        if picture:
            return
        self.tap("enter")                       # on from the title picture

    def call(self):
        self.machine.type(f"CALL &{START:04X}").wait(2)
        return self

    def wait(self, seconds):
        self.machine.wait(round(seconds, 4))
        return self

    def down(self, *names):
        for name in names:
            self.machine.command(f"key-down {name}")
        return self

    def up(self, *names):
        for name in names:
            self.machine.command(f"key-up {name}")
        return self

    def tap(self, name, seconds=0.5):
        return self.down(name).wait(0.06).up(name).wait(seconds)

    def bytes(self, name, count):
        return bytes(self.machine.peek(CPU, "memory", self.address[name], count))

    def get(self, name):
        return self.bytes(name, 1)[0]

    def word(self, name):
        return int.from_bytes(self.bytes(name, 2), "little")

    def put(self, name, *values):
        self.machine.poke(CPU, "memory", self.address[name], bytes(values))
        return self

    @property
    def text(self):
        """The LCD lines. The reversed space of the headings reads as a space."""
        return [line.replace("\\xDB", " ").strip() for line in self.machine.lcd]

    def basic_works(self):
        self.machine.type("PRINT 6*7").wait(1)
        return any(line.strip() == "42" for line in self.text)

    def level(self, number):
        """From the choice of the level into the level."""
        return self.put("level", number - 1).tap("enter", 0.1)

    def open_ground(self):
        """On the way, without obstacles, as long as keep() is called at least once in 5 seconds."""
        self.level(1)
        while self.word("stationX") != 1000:
            self.keep().wait(0.1)
        return self

    def keep(self):
        return self.put("gap", FREE, 0).put("rovers", 5)

    def place(self, x):
        """The rover to screen column x."""
        return self.put("roverPos", x * 8 & 0xFF, x * 8 >> 8)

    def rock(self, width, hard=False):
        """A rock comes at the right edge."""
        return self.keep().put("rockWidth", width).put("rockHard", hard).put("rock", width)

    def crater(self, width):
        return self.keep().put("crater", width)

    def drifter(self, kind):
        """A drifter comes."""
        return self.put("drifters", 1, kind, 243 if kind == CRAB else 156, 2 if kind == CRAB else 1, 0, 0)

    def drifter_there(self):
        return self.get("drifters") != 0

    def bombs(self):
        """Rows of the bombs, NONE: no bomb."""
        return self.bytes("bombs", 18)[1::3]

    def ahead(self):
        """Obstacles on the screen: (first column, width, kind)."""
        left, upper, lower = self.get("left"), self.bytes("upper", 256), self.bytes("lower", 256)
        result, first = [], None
        for x in range(157):
            column = (left + x) & 0xFF
            kind = None if x == 156 else "rock" if upper[column] else None if lower[column] & 4 else "crater"
            if kind and first is None:
                first = (x, kind)
            elif not kind and first:
                result.append((first[0], x - first[0], first[1]))
                first = None
        return result


@pytest.fixture
def picture(make_machine):
    """MOON just loaded and started."""
    return Moon(make_machine(model="PC-1600", slot_1="CE-161"), picture=True)


@pytest.fixture
def title(make_machine):
    """The choice of the level."""
    return Moon(make_machine(model="PC-1600", slot_1="CE-161"))


@pytest.fixture
def way(title):
    return title.open_ground()
