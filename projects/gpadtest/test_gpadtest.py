"""GPADTEST in the emulator. Run: python3 -m pytest projects/gpadtest -n auto

The emulator has no MEP r4 and no gamepad ports. After loading, the tests overwrite the start of
sdkDetectGamepad and sdkReadGamepad in the emulator's memory, the BIN stays unchanged: the first gives TRUE, the
second copies a GamepadState from a table in free RAM, which the tests write. conftest.py checks what this relies on.
"""

import pytest

from conftest import BINARY, FIELDS, PROJECT, symbol, table_address

CPU = "SC7852"

IDLE = dict(joystick=0, leftX=8, leftY=8, rightX=8, rightY=8, tl2=0, tr2=0, buttons=0, dpad=0)
assert list(IDLE) == FIELDS
SOUTH, EAST, WEST, NORTH, TL, TR, START = (1 << bit for bit in range(7))
LEFT, RIGHT, UP, DOWN = 0x01, 0x02, 0x04, 0x08

# middles of the drawn parts, as main.c places them
LSTICK, RSTICK, STICK_Y = 15, 140, 15
DPAD, BUTTONS, CROSS_Y, STEP = 52, 103, 15, 6          # middle dot of the middle box
TOGGLES = {"TL": (45, 1), "TR": (110, 1), "START": (77, 8)}
BITS_X, BITS_Y = 78, 28                                  # middle dot of the box of b0


class Pad:
    def __init__(self, machine):
        self.machine = machine
        self.table = table_address()

    def attach(self):
        self.machine.poke(CPU, "memory", symbol("_sdkDetectGamepad"), bytes([0x3E, 1, 0xC9]))   # LD A,TRUE; RET
        read = bytes([0xEB, 0x21, self.table & 0xFF, self.table >> 8, 0x01, len(FIELDS), 0x00,
                      0xED, 0xB0, 0xC9])                                                # EX DE,HL; LD HL,table;
        self.machine.poke(CPU, "memory", symbol("_sdkReadGamepad"), read)                # LD BC,9; LDIR; RET
        return self.set()

    def set(self, **values):
        state = {**IDLE, **values}
        self.machine.poke(CPU, "memory", self.table, bytes(state[name] for name in FIELDS))
        return self

    def dots(self):
        return self.machine.wait(0.3).display()["rows"]


def start(machine, attach=True, **values):
    machine.key("mode").type("NEW0").key("mode").wait(1)
    machine.load(BINARY)
    pad = Pad(machine)
    if attach:
        pad.attach().set(**values)
    machine.type("CALL &D000").wait(1)
    return pad


def filled(dots, x, y):
    """The 3 x 3 dots around (x, y) are set."""
    return all(dots[y + dy][x + dx] for dx in (-1, 0, 1) for dy in (-1, 0, 1))


def test_no_module(make_machine):
    pad = start(make_machine(), attach=False)
    assert pad.machine.lcd[:2] == ["No gamepad ports found.", "Needs MEP r4, software 7.1"]


def test_no_module_any_key_ends(make_machine):
    pad = start(make_machine(), attach=False)
    pad.machine.key("A").wait(1)
    assert "No gamepad" not in "".join(pad.machine.lcd)


def test_idle(make_machine):
    dots = start(make_machine()).dots()
    assert filled(dots, LSTICK, STICK_Y) and filled(dots, RSTICK, STICK_Y)
    assert not any(dots[y][x] for x in (35, 36, 37, 118, 119, 120) for y in range(1, 31))   # bars empty
    for x in (DPAD, BUTTONS):
        for mx, my in ((x, CROSS_Y - STEP), (x - STEP, CROSS_Y), (x + STEP, CROSS_Y), (x, CROSS_Y + STEP)):
            assert not dots[my][mx]                                                    # frames only
    for mx, my in TOGGLES.values():
        assert not dots[my + 1][mx] or my == 1
    assert not any(dots[BITS_Y][BITS_X + 4 * bit] for bit in range(8))


@pytest.mark.parametrize("x,y", [(1, 1), (15, 15), (1, 15), (15, 1), (8, 1), (4, 12)])
def test_sticks(make_machine, x, y):
    dots = start(make_machine(), leftX=x, leftY=y, rightX=16 - x, rightY=16 - y).dots()
    assert filled(dots, LSTICK + (x - 8) * 2, STICK_Y + (y - 8) * 2)
    assert filled(dots, RSTICK + (8 - x) * 2, STICK_Y + (8 - y) * 2)


@pytest.mark.parametrize("value", [1, 7, 15])
def test_triggers(make_machine, value):
    dots = start(make_machine(), tl2=value, tr2=15 - value).dots()
    for bar, level in ((35, value), (118, 15 - value)):
        column = [dots[y][bar + 1] for y in range(1, 31)]
        assert column == [0] * (30 - 2 * level) + [1] * (2 * level)


@pytest.mark.parametrize("bit,dx,dy", [(UP, 0, -1), (LEFT, -1, 0), (RIGHT, 1, 0), (DOWN, 0, 1)])
def test_dpad(make_machine, bit, dx, dy):
    dots = start(make_machine(), dpad=bit).dots()
    assert filled(dots, DPAD + dx * STEP, CROSS_Y + dy * STEP)
    assert not dots[CROSS_Y - dy * STEP][DPAD - dx * STEP]


@pytest.mark.parametrize("bit,dx,dy", [(NORTH, 0, -1), (WEST, -1, 0), (EAST, 1, 0), (SOUTH, 0, 1)])
def test_buttons(make_machine, bit, dx, dy):
    dots = start(make_machine(), buttons=bit).dots()
    assert filled(dots, BUTTONS + dx * STEP, CROSS_Y + dy * STEP)
    assert not dots[CROSS_Y - dy * STEP][BUTTONS - dx * STEP]


@pytest.mark.parametrize("name,bit", [("TL", TL), ("TR", TR), ("START", START)])
def test_shoulder_and_start(make_machine, name, bit):
    dots = start(make_machine(), buttons=bit).dots()
    x, y = TOGGLES[name]
    assert dots[y + 1][x]
    for other, (ox, oy) in TOGGLES.items():
        if other != name:
            assert not dots[oy + 1][ox]


@pytest.mark.parametrize("bit", range(8))
def test_joystick_bits(make_machine, bit):
    dots = start(make_machine(), joystick=1 << bit).dots()
    assert [dots[BITS_Y][BITS_X + 4 * b] for b in range(8)] == [int(b == bit) for b in range(8)]


def test_follows_changes(make_machine):
    pad = start(make_machine())
    assert not pad.dots()[CROSS_Y + STEP][BUTTONS]
    assert filled(pad.set(buttons=SOUTH).dots(), BUTTONS, CROSS_Y + STEP)
    assert not pad.set().dots()[CROSS_Y + STEP][BUTTONS]


def test_break_ends(make_machine):
    pad = start(make_machine(), buttons=SOUTH)
    pad.machine.key("break").wait(1)
    assert [line.strip() for line in pad.machine.lcd] == ["", ">", "", ""]
    rows = pad.machine.display()["rows"]
    assert not any(rows[y][x] for y in range(32) for x in range(6, 156))   # nothing left of the picture
