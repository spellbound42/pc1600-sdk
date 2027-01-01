"""The gamepad. The emulator has no MEP r4, so the read of its port in the SDK is replaced: IN A,(port) becomes
LD A,value."""

import pytest

from conftest import CPU, START, area

LEFT, RIGHT, UP, DOWN, TL, TR, SOUTH, EAST = 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80
WEST, NORTH, START_BUTTON = 0x0400, 0x0800, 0x4000      # the upper byte is on port &96
JOYSTICK, BUTTONS, IN_A, LD_A = 0x92, 0x96, 0xDB, 0x3E


def pad_of(ship):
    """Sets the buttons. The MEP r4 is taken as found."""
    code = ship.machine.peek(CPU, "memory", START, area("_GSFINAL")[1] - START)
    places = [n + START for n in range(len(code) - 1) if code[n] == IN_A and code[n + 1] == JOYSTICK]
    others = [n + START for n in range(len(code) - 1) if code[n] == IN_A and code[n + 1] == BUTTONS]
    assert len(places) == 1 and len(others) == 1

    def push(buttons):
        for place in places:
            ship.machine.poke(CPU, "memory", place, bytes([LD_A, buttons & 0xFF]))
        for place in others:
            ship.machine.poke(CPU, "memory", place, bytes([LD_A, buttons >> 8]))
        return ship

    push(0).put("_sdkGamepadFound", 1)
    return push


@pytest.fixture
def pad(ship):
    push = pad_of(ship)
    push(0).frame(2)
    return push


def in_title(title, button):
    push = pad_of(title)
    title.machine.wait(0.3)
    push(button).machine.wait(0.3)
    push(0).machine.wait(0.5)
    return title


@pytest.mark.parametrize("button", [SOUTH, TR, WEST, NORTH])
def test_any_button_leaves_the_title(title, button):
    in_title(title, button).shows("Stage:", "Start:ENTER")


@pytest.mark.parametrize("button", [TL, EAST, START_BUTTON])
def test_back_in_the_title_ends(title, button):
    assert in_title(title, button).is_basic()


@pytest.mark.parametrize("button", [LEFT, RIGHT, UP, DOWN])
def test_directions_do_not_leave_the_title(title, button):
    assert in_title(title, button).title_there()


@pytest.mark.parametrize("button, step", [(LEFT, -1), (RIGHT, 1)])
def test_turn(pad, button, step):
    before = pad(0).get("heading")
    assert (pad(button).frame(5).get("heading") - before) * step % 32 in (5, 7)


@pytest.mark.parametrize("button", [UP, TL, EAST])
def test_thrust(pad, button):
    game = pad(button).frame(3)
    assert game.things("ship")[0].dy < 0 and game.things("flame")[0].type == "flame"


@pytest.mark.parametrize("button", [TR, SOUTH])
def test_shoot(pad, button):
    game = pad(button).frame(2)
    assert sum(t.type == "shot" for t in game.things("shots", 4)) == 1


def press(pad, button):
    """On a page, while the machine runs."""
    pad(button).machine.wait(0.4).run()
    game = pad(0)
    game.machine.wait(0.4).run()
    return game


def push_shortly(pad, button):
    """Within the first second of a page."""
    pad(button).machine.wait(0.1).run()
    game = pad(0)
    game.machine.wait(0.1).run()
    return game


def stage_done(pad):
    """The page has just come."""
    game = pad(0).put("stage", 0).put("wave", 3).no_asteroids()
    game.machine.send("resume")
    for _ in range(200):
        if "Press ENTER" in game.machine.wait(0.05).lcd[3]:
            return game.shows("Stage done")
    raise AssertionError("no page")


def flies(game):
    game.machine.send("pause")
    return game.frame(2).things("ship")[0].type


@pytest.mark.parametrize("button", [SOUTH, TR])
def test_page_go_on(pad, button):
    """Not in the first second: the player may still be shooting."""
    game = stage_done(pad)
    push_shortly(pad, button)
    push_shortly(pad, button).shows("Stage done")
    game.machine.wait(1)
    game.shows("Stage done")
    press(pad, button)
    assert flies(game) and game.get("stage") == 1


@pytest.mark.parametrize("button", [TL, EAST, START_BUTTON])
def test_page_back(pad, button):
    """Not in the first second: the player may still be thrusting. Held it does not end the program."""
    game = stage_done(pad)
    push_shortly(pad, button)
    push_shortly(pad, button).shows("Stage done")
    game.machine.wait(1)
    game.shows("Stage done")
    pad(button).machine.wait(1.5).run()
    game.shows("Stage:", "Start:ENTER")


@pytest.mark.parametrize("button", [SOUTH, EAST, START_BUTTON])
def test_held_does_not_leave_a_page(pad, button):
    """Neither from the game on nor from the first second, it has to be pressed anew."""
    game = stage_done(pad)
    game.machine.wait(0.5).run()
    pad(button).machine.wait(2).run()
    game.shows("Stage done")
    pad(0).machine.wait(0.2).run()
    press(pad, button)
    assert "Stage done" not in game.machine.lcd[0].replace("\\xDB", " ")


@pytest.mark.parametrize("button", [UP, DOWN, LEFT, RIGHT, WEST, NORTH])
def test_other_buttons_do_not_leave_a_page(pad, button):
    stage_done(pad).machine.wait(1.2).run()
    press(pad, button).shows("Stage done")


@pytest.mark.parametrize("button", [START_BUTTON, SOUTH, TR])
def test_game_over_leads_to_the_start_page(pad, button):
    game = pad(0).put("lives", 1).put("ship", 0, 0).run(2.5).shows("GAME OVER")
    press(pad, button).shows("Stage:", "Start:ENTER")


def test_final_scene(pad):
    """Only Start does something, it leads to the page at once."""
    game = pad(0).put("stage", 4).put("wave", 3).no_asteroids()
    while not game.get("leaving"):
        game.frame()
    for button in (SOUTH, TR, TL, EAST, UP, WEST, NORTH):
        x = game.things("ship")[0].x
        pad(button).frame(2)
        assert game.get("leaving") and game.things("ship")[0].x > x and not game.things("shots")[0].type
    game.put("stage", 0)
    pad(START_BUTTON).run(0.3)              # the flight would take seconds, then comes the fanfare of 1.6 s
    pad(0).run(2).shows("CONGRATULATIONS!")


def test_start_aborts_the_game(pad):
    """As BREAK. Held it counts once, pressed again it ends the program."""
    pad(START_BUTTON).run(1.5).shows("Stage:", "Start:ENTER")
    pad(0).machine.wait(0.3).run()
    assert press(pad, START_BUTTON).is_basic()


@pytest.mark.parametrize("button", [SOUTH, TR])
def test_start_page_starts_the_game(pad, button):
    game = pad(START_BUTTON).run(0.5)
    pad(0).machine.wait(0.3).run()
    game.shows("Stage:").put("wave", 9)
    pad(button).machine.wait(1.5).run()
    assert flies(game) and game.get("wave") < 3 and game.get("lives") == 3


@pytest.mark.parametrize("button", [TL, EAST, START_BUTTON])
def test_start_page_back_ends(pad, button):
    pad(START_BUTTON).run(0.5)
    pad(0).machine.wait(0.3).run()
    assert press(pad, button).is_basic()


@pytest.mark.parametrize("button", [UP, DOWN, WEST, NORTH])
def test_start_page_ignores_other_buttons(pad, button):
    pad(START_BUTTON).run(0.5)
    pad(0).machine.wait(0.3).run()
    press(pad, button).shows("Stage:", "Start:ENTER")


def pause(pad):
    game = pad(0).down("p").run(0.1).up("p")
    game.machine.wait(0.05).run()
    return game.shows("PAUSE")


@pytest.mark.parametrize("button", [TR, SOUTH, WEST, NORTH])
def test_any_button_ends_the_pause(pad, button):
    game = pause(pad)
    push_shortly(pad, button).shows("PAUSE")
    game.machine.wait(1).run()
    press(pad, button)
    assert "PAUSE" not in game.machine.lcd[0] and flies(game)


@pytest.mark.parametrize("button", [TL, EAST, START_BUTTON])
def test_back_in_the_pause(pad, button):
    """Not in the first second. Held it does not end the program."""
    game = pause(pad)
    push_shortly(pad, button).shows("PAUSE")
    game.machine.wait(1).run()
    game.shows("PAUSE")
    pad(button).machine.wait(1.5).run()
    game.shows("Stage:", "Start:ENTER")


def test_directions_do_not_end_the_pause(pad):
    pause(pad).machine.wait(1.2).run()
    for button in (UP, DOWN, LEFT, RIGHT):
        press(pad, button).shows("PAUSE")
