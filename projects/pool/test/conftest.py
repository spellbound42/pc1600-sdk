"""Fixtures and helpers of the POOL suite.

Run in this folder after make: python3 -m pytest -n auto
"""

import re
from pathlib import Path

import pytest

pytest_plugins = ["calcu_testkit"]

PROJECT = Path(__file__).resolve().parents[1]
BINARY = PROJECT / "POOL.BIN"
MAP = PROJECT / "build/POOL.map"
LISTING = PROJECT / "build/main.lst"
START = 0xC0C5
CPU = "SC7852"
DATA_LIMIT = 0xEBD7         # the work area of the CE-1600F begins here
BANK = {"bank": 0}          # of the program: the ROM has code at the same addresses in other banks
BALLS = 6
OBJECT_SIZE = 14
CUE, BALL = "cue", "ball"                  # kinds
AIMING, ROLLING, OVER = range(3)            # phases


def area(name):
    match = re.search(rf"^{name}\s+([0-9A-F]{{8}})\s+([0-9A-F]{{8}}) =", MAP.read_text(), re.M)
    return int(match[1], 16), int(match[1], 16) + int(match[2], 16)


def pytest_sessionstart(session):
    sources = [*PROJECT.glob("*.c"), PROJECT / "title.txt", PROJECT / "packtitle.py", PROJECT / "Makefile"]
    if not BINARY.exists() or any(s.stat().st_mtime > BINARY.stat().st_mtime for s in sources):
        pytest.exit(f"{BINARY.name} is missing or older than its sources: run make in projects/pool", 1)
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


class Game:
    """A PC-1600 with the title picture, start() leads to the table. From there on the machine stands still when a
    picture is ready for the LCD.

    A ball is [kind, x, y, dx, dy] in dots, the first one is the cue ball.
    """

    def __init__(self, machine):
        self.machine, self.at = machine, symbols()
        machine.key("mode").type("NEW0").key("mode").wait(1)
        machine.load(BINARY)
        machine.command(f"type CALL &{START:04X}").wait(1)

    def end_title(self, key="space"):
        self.machine.send(f"key-down {key}")
        self.machine.wait(0.3).send(f"key-up {key}")
        self.machine.send("pause")
        return self.frame(2)

    def start(self):
        """Again, without the title."""
        # not type(): it waits until the machine rests, which a running game never does
        self.machine.command(f"type CALL &{START:04X}").wait(1)
        self.machine.send("pause")
        return self.frame()

    def run_to(self, name):
        """Milliseconds."""
        return 1000 * self.machine.run_to(CPU, self.at[name], 5, **BANK)

    def frame(self, count=1):
        for _ in range(count):
            self.run_to("sdkLoadLcd")
        return self

    def tap(self, key):
        self.machine.send(f"key-down {key}")
        self.frame(2)
        self.machine.send(f"key-up {key}")
        return self.frame(2)

    def push(self, key):
        """A key that ends the game: the new table comes when it is up. The machine runs afterwards."""
        self.machine.send(f"key-down {key}")
        self.machine.send("resume")
        self.machine.wait(0.5).send(f"key-up {key}")
        self.machine.wait(0.5)
        return self

    def is_basic(self):
        """The program has ended: BASIC calculates."""
        # not type(): it waits until the machine rests, which a running game never does. lcd runs the steps.
        self.machine.command("type PRINT 7*6").wait(1)
        return any("42" in row for row in self.machine.lcd)

    def pause(self):
        self.machine.send("pause")
        return self.frame(2)

    def peek(self, name, count=1):
        return self.machine.peek(CPU, "memory", self.at[name], count)

    def get(self, name):
        return self.peek(name)[0]

    def set(self, name, *values):
        self.machine.poke(CPU, "memory", self.at[name], bytes(values))
        return self

    @property
    def rests(self):
        return self.get("phase") != ROLLING

    def finish(self):
        """Until the shot is over."""
        for _ in range(500):
            if self.frame().rests:
                return self.frame()
        raise AssertionError("the balls do not come to rest")

    def end_page(self):
        """After the last ball: until the music is over."""
        while self.frame().get("untilMusic"):
            pass
        return self.frame(2)

    @property
    def kinds(self):
        """Address of a type: kind. A ball that is falling is not in it."""
        return {self.at["cueType"]: CUE, self.at["ballType"]: BALL}

    @property
    def balls(self):
        data, result = self.peek("balls", BALLS * OBJECT_SIZE), []
        for n in range(0, len(data), OBJECT_SIZE):
            word = lambda offset, signed: int.from_bytes(data[n + offset:][:2], "little", signed=signed) / 256
            kind = self.kinds.get(data[n] | data[n + 1] << 8)
            if kind is not None:
                result.append([kind, word(7, False), word(9, False), word(2, True), word(4, True)])
        return result

    def place(self, *balls):
        """These balls and no others. The game goes on as if they had always been there."""
        data = b""
        address = {kind: at for at, kind in self.kinds.items()}
        word = lambda dots: (round(dots * 256) % 0x10000).to_bytes(2, "little")
        for kind, x, y, dx, dy in balls:
            data += address[kind].to_bytes(2, "little") + word(dx) + word(dy) + b"\0" + word(x) + word(y) + b"\0\1\0"
        self.machine.poke(CPU, "memory", self.at["balls"], data.ljust(BALLS * OBJECT_SIZE, b"\0"))
        return self.set("left", sum(ball[0] == BALL for ball in balls))

    def aim(self, degrees, strength):
        """Sets the aim, 0 = right, 90 = down."""
        step = round(degrees * 1024 / 360) % 1024
        return self.set("angle", step & 255, step >> 8).set("strength", strength)


@pytest.fixture
def title(make_machine):
    return Game(make_machine())


@pytest.fixture
def game(title):
    return title.end_title()
