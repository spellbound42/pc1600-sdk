"""The gamepad. The emulator has no MEP r4, so the reads of its ports in the SDK are replaced: IN A,(port) becomes
LD A,value."""

import re

import pytest

from conftest import CPU, MAP, PLAYER_RIGHT, Level, keys, keys_timed, lcd_dots, passwords, screen, start, symbol
from test_game import LEVEL_1
from test_screens import TITLE, preview

LEFT, RIGHT, UP, DOWN, TL, TR, SOUTH, EAST = 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80
WEST, NORTH, START_BUTTON = 0x0400, 0x0800, 0x4000      # the upper byte is on port &96
JOYSTICK, BUTTONS = 0x92, 0x96
IN_A, LD_A = 0xDB, 0x3E
MOVES = {"left": LEFT, "right": RIGHT, "up": UP, "down": DOWN, "button": SOUTH, "east": EAST, "l1": TL, "r1": TR,
         "west": WEST, "north": NORTH, "start": START_BUTTON}


class Pad:
    """The machine with a gamepad at rest. The MEP r4 is taken as found."""

    def __init__(self, machine):
        self.machine = machine
        self.places = {JOYSTICK: [], BUTTONS: []}
        starts = [int(a, 16) for a in re.findall(r"^\s+([0-9A-F]{8})\s+_\w+\s", MAP.read_text(), re.M)]
        start = symbol("__sdkReadGamepadButtons")
        code = machine.peek(CPU, "memory", start, min(a for a in starts if a > start) - start)
        for n in range(len(code) - 1):
            if code[n] == IN_A and code[n + 1] in self.places:
                self.places[code[n + 1]].append(start + n)
        assert [len(p) for p in self.places.values()] == [1, 1]
        self.set(0)
        machine.poke(CPU, "memory", symbol("__sdkGamepadFound"), bytes([1]))

    def set(self, controls):
        for port, value in ((JOYSTICK, controls & 0xFF), (BUTTONS, controls >> 8)):
            for address in self.places[port]:
                self.machine.poke(CPU, "memory", address, bytes([LD_A, value]))

    def hold(self, controls, seconds):
        self.set(controls)
        self.machine.wait(seconds)
        return self

    def push(self, moves):
        """Short pushes one after the other, the stick and the button at rest in between."""
        for move in moves.split():
            self.hold(MOVES[move], 0.1).hold(0, 0.35)
        return self

    @property
    def dots(self):
        return lcd_dots(self.machine)


@pytest.fixture
def pad(title):
    return Pad(title)


@pytest.fixture
def play(pad):
    """Level 1, started with the gamepad."""
    return pad.push("button button")


def zoom(level, top=None):
    return [level.zoom_dots(top, door=door) for door in (True, False)]


def test_without_the_mep_no_gamepad_is_found(title):
    assert title.peek(CPU, "memory", symbol("__sdkGamepadFound"), 1) == bytes(1)


def test_a_stick_and_one_button_are_enough_for_a_level(play):
    assert play.dots == Level(1).dots()
    play.push(LEVEL_1.replace("space", "button"))
    assert screen(play.machine)[0] == "      Level 1 done!"
    play.push("left right up down north west")
    assert screen(play.machine)[0] == "      Level 1 done!", "no action, so it does not go on"
    assert play.push("button").dots == Level(2).dots()
    assert preview(play.push("start").machine, 2)
    assert preview(play.push("left").machine, 1)
    assert preview(play.push("right").machine, 2)
    assert preview(play.push("up").machine, 2, top=0)
    assert preview(play.push("down").machine, 2, top=3)


@pytest.mark.parametrize("move", ["button", "r1", "north", "west"])
def test_other_buttons_leave_the_title(pad, move):
    assert screen(pad.push("left right up down").machine) == TITLE
    assert preview(pad.push(move).machine, 1)


@pytest.mark.parametrize("move", ["l1", "east", "start"])
def test_back_in_the_title_ends(pad, move):
    assert pad.push(move).machine.wait(1).lcd[1].startswith(">")


@pytest.mark.parametrize("move", ["button", "r1"])
def test_buttons_that_start_a_level(pad, move):
    assert preview(pad.push("button north west").machine, 1)
    assert pad.push(move).dots == Level(1).dots()


@pytest.mark.parametrize("move", ["l1", "east", "start"])
def test_back_in_the_level_select(pad, move):
    assert screen(pad.push("button " + move).machine) == TITLE


def test_a_held_button_counts_once(pad):
    """On through one screen only: from the title, into the level, out of it."""
    assert preview(pad.hold(SOUTH, 1.5).machine, 1)
    assert pad.hold(0, 0.3).hold(SOUTH, 1.5).dots == Level(1).dots()
    assert preview(pad.hold(0, 0.3).hold(START_BUTTON, 1.5).machine, 1)
    assert screen(pad.hold(0, 0.3).hold(START_BUTTON, 1.5).machine) == TITLE


def test_west_does_nothing_in_the_game(play):
    assert play.push("west").dots == Level(1).dots()


def test_start_gives_up(play):
    assert preview(play.push("start").machine, 1)


def test_r1_picks_up_as_the_button_does(play):
    play.push(LEVEL_1.replace("space", "r1"))
    assert screen(play.machine)[0] == "      Level 1 done!"


@pytest.mark.parametrize("move", ["l1", "east", "start"])
def test_back_on_the_page_after_a_level(play, move):
    """To the level select, the next level is unlocked."""
    play.push(LEVEL_1.replace("space", "button"))
    assert preview(play.push(move).machine, 2)


@pytest.mark.parametrize("move", ["button", "r1"])
def test_on_from_the_page_after_a_level(play, move):
    play.push(LEVEL_1.replace("space", "button"))
    assert play.push(move).dots == Level(2).dots()


@pytest.mark.parametrize("button", [SOUTH, EAST])
def test_a_button_held_from_the_level_does_not_leave_the_page(play, button):
    play.push(LEVEL_1.replace("space", "button").removesuffix(" left"))
    play.set(LEFT | button)                 # the last step, the first entry that fits is the direction
    assert screen(play.machine.wait(1.5))[0] == "      Level 1 done!"
    assert screen(play.hold(button, 1).machine)[0] == "      Level 1 done!"
    play.hold(0, 0.3).hold(button, 0.3).hold(0, 0.3)
    assert screen(play.machine)[0] != "      Level 1 done!"


@pytest.mark.parametrize("move", ["button", "r1", "start", "l1", "east"])
def test_congratulations_lead_to_the_level_select(make_machine, move):
    pad = Pad(start(make_machine(model="PC-1600"), level_count=1))
    pad.push("button button " + LEVEL_1.replace("space", "button"))
    assert screen(pad.push("up left north west").machine)[1] == "     CONGRATULATIONS!"
    assert preview(pad.push(move).machine, 1)


@pytest.mark.parametrize("move, button", [("l1", TL), ("east", EAST)])
def test_the_zoom_opens_and_closes(play, move, button):
    level = Level(1)
    assert play.push(move).dots in zoom(level)
    assert play.push("left right button r1 north west").dots in zoom(level)     # ignored
    assert play.hold(button, 1.5).dots == level.dots()      # held it does not open again
    assert play.hold(0, 0.3).dots == level.dots()


def test_start_closes_the_zoom(play):
    """As BREAK. Held it does not give up the level."""
    level = Level(1)
    assert play.push("l1").dots in zoom(level)
    assert play.hold(START_BUTTON, 1.5).dots == level.dots()
    assert preview(play.hold(0, 0.3).push("start").machine, 1)


def test_up_and_down_scroll_in_the_zoom(pad):
    level = Level(4)
    top = level.zoom_top()
    assert top > 0
    keys_timed(pad.push("button").machine, "p " + " ".join(passwords()[3].lower()) + " enter enter")
    assert pad.push("l1").dots in zoom(level, top)
    assert pad.push("up").dots in zoom(level, max(0, top - 4))
    assert pad.push("down").dots in zoom(level, min(level.height - 8, max(0, top - 4) + 4))


def test_up_and_down_scroll_and_north_centres(play):
    level = Level(1)
    x, y = level.view
    assert play.push("up").dots == level.dots(view=(x, y - 1))
    assert play.push("up").dots == level.dots(view=(x, y - 2))
    assert play.push("down").dots == level.dots(view=(x, y - 1))
    assert play.push("north").dots == level.dots()


def test_a_held_stick_scrolls_on(play):
    level = Level(1)
    x, y = level.view
    assert play.hold(UP, 0.25).dots == level.dots(view=(x, y - 1))
    assert play.hold(UP, 0.35).dots == level.dots(view=(x, y - 2))
    assert play.hold(UP, 1.5).dots == level.dots(view=(x, -1))
    assert play.hold(0, 0.3).hold(DOWN, 1.6).dots == level.dots(view=(x, level.height - 3))


def test_a_held_stick_walks_on(play):
    level = Level(1)
    x, y = level.player
    assert play.push("right").dots == level.dots(tile=PLAYER_RIGHT)
    assert play.hold(RIGHT, 0.25).dots == level.dots(player=(x + 1, y), tile=PLAYER_RIGHT)
    assert play.hold(RIGHT, 0.35).dots == level.dots(player=(x + 2, y), tile=PLAYER_RIGHT)


def test_a_held_stick_walks_on_after_a_fall(play):
    """From the last wall of level 1 down to the door in one go, at the pace of the even ground."""
    m = play.push(LEVEL_1.replace("space", "button").removesuffix(" left left left")).machine
    play.set(LEFT)
    times = [m.run_to(CPU, symbol("_sdkLoadLcd"), 1) for _ in range(5)]     # step, 2 lines down, 2 steps
    assert max(times[1:3]) < 0.15
    assert all(0.15 < t < 0.25 for t in times[3:])
    m.send("resume")
    assert screen(m.wait(0.5))[0] == "      Level 1 done!"
    assert screen(play.hold(0, 0.3).machine)[0] == "      Level 1 done!"


def test_a_held_key_does_not_walk_on(play):
    level = Level(1)
    x, y = level.player
    keys(play.machine, "right")
    play.machine.command("key-down right").wait(1)
    assert play.dots == level.dots(player=(x + 1, y), tile=PLAYER_RIGHT)
    play.machine.command("key-up right")
