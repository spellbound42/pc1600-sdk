"""The gamepad. The emulator has no MEP r4, so the read of its port in the SDK is replaced: IN A,(port) becomes
LD A,value."""

import pytest

from conftest import AIMING, BALL, CPU, CUE, OVER, ROLLING, START, area

LEFT, RIGHT, UP, DOWN, TL, TR, SOUTH, EAST = 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80
WEST, NORTH, START_BUTTON = 0x0400, 0x0800, 0x4000      # the upper byte is on port &96
JOYSTICK, BUTTONS, IN_A, LD_A = 0x92, 0x96, 0xDB, 0x3E


def pad_of(game):
    """Sets the buttons. The MEP r4 is taken as found."""
    code = game.machine.peek(CPU, "memory", START, area("_GSFINAL")[1] - START)
    places, others = ([n + START for n in range(len(code) - 1) if code[n] == IN_A and code[n + 1] == port]
                      for port in (JOYSTICK, BUTTONS))
    assert places and others

    def push(buttons):
        for group, value in ((places, buttons & 0xFF), (others, buttons >> 8)):
            for place in group:
                game.machine.poke(CPU, "memory", place, bytes([LD_A, value]))
        return game

    push(0).set("_sdkGamepadFound", 1)
    return push


@pytest.fixture
def pad(game):
    push = pad_of(game)
    push(0).frame(2)
    return push


def angle(game):
    return int.from_bytes(game.peek("angle", 2), "little") % 1024


def test_aim(pad):
    assert 0 < angle(pad(RIGHT).frame(2)) < 5
    pad(0).frame(2).set("angle", 0, 0)
    assert 1019 < angle(pad(LEFT).frame(2)) < 1024
    assert pad(UP).frame(2).get("strength") == 5
    assert pad(DOWN).frame(2).get("strength") == 4


@pytest.mark.parametrize("button", [SOUTH, TR])
def test_shoot(pad, button):
    game = pad(button).frame(2)
    assert game.get("phase") == ROLLING and game.get("shots") == 1


@pytest.mark.parametrize("button", [TL, EAST, WEST, NORTH])
def test_no_effect_in_the_game(pad, button):
    game = pad(button).frame(5)
    assert game.get("phase") == AIMING and game.get("shots") == 0 and angle(game) == 0


def cleared(pad):
    """The last ball falls, the music is over."""
    game = pad(0).set("shots", 5).place([CUE, 92, 5, 0, 0], [BALL, 102, 15, 0, 0]).aim(45, 3)
    pad(SOUTH).frame(2)
    pad(0).finish().end_page()
    assert game.get("phase") == OVER
    return game


def push_and_leave(pad, button):
    pad(button).machine.send("resume")
    pad(button).machine.wait(0.3)
    pad(0).machine.wait(0.3)
    return pad(0).pause()


@pytest.mark.parametrize("button", [SOUTH, TR])
def test_on_after_the_end(pad, button):
    cleared(pad)
    game = push_and_leave(pad, button)
    assert game.get("phase") == AIMING and game.get("shots") == 0


@pytest.mark.parametrize("button", [EAST, TL, START_BUTTON])
def test_back_after_the_end(pad, button):
    """The end of the program."""
    game = cleared(pad)
    pad(button).machine.send("resume")
    game.machine.wait(0.5)
    assert game.is_basic()


@pytest.mark.parametrize("button", [LEFT, UP, WEST, NORTH])
def test_no_effect_after_the_end(pad, button):
    cleared(pad)
    assert push_and_leave(pad, button).get("phase") == OVER


@pytest.mark.parametrize("button", [START_BUTTON, SOUTH, EAST])
def test_held_from_before_the_end(pad, button):
    """It counts only when it was up. Start is pressed when the music begins, before that it would give a new table."""
    game = pad(0).set("shots", 5).place([CUE, 92, 5, 0, 0], [BALL, 102, 15, 0, 0]).aim(45, 3)
    pad(SOUTH).frame(2)
    pad(0).finish()
    while game.get("untilMusic") > 2:
        game.frame()
    game.run_to("playMusic")
    pad(button).frame(10)
    assert game.get("phase") == OVER and game.get("untilMusic") == 0
    pad(0).frame(3)
    if button == SOUTH:
        assert push_and_leave(pad, button).get("phase") == AIMING


def test_start(pad):
    """As BREAK: a new table, on a new table the end. Held it counts once."""
    pad(SOUTH).frame(5)
    game = pad(START_BUTTON).frame(20)
    assert game.get("phase") == AIMING and game.get("shots") == 0
    pad(0).frame(3)
    pad(START_BUTTON).machine.send("resume")
    game.machine.wait(0.5)
    assert game.is_basic()


@pytest.mark.parametrize("button", [SOUTH, TR, WEST, NORTH])
def test_title(title, button):
    """A button ends it and does nothing else, also while it is held."""
    push = pad_of(title)
    title.machine.wait(0.3)
    push(button).machine.wait(0.3)
    title.pause()
    assert title.get("phase") == AIMING and title.get("shots") == 0


@pytest.mark.parametrize("button", [LEFT, UP])
def test_directions_do_not_end_the_title(title, button):
    push = pad_of(title)
    title.machine.wait(0.3)
    before = title.machine.display()["rows"]
    push(button).machine.wait(0.5)
    assert title.machine.display()["rows"] == before


@pytest.mark.parametrize("button", [EAST, TL, START_BUTTON])
def test_back_in_the_title_ends(title, button):
    """As BREAK."""
    push = pad_of(title)
    title.machine.wait(0.3)
    push(button).machine.wait(0.3)
    push(0).machine.wait(0.5)
    assert title.is_basic()
