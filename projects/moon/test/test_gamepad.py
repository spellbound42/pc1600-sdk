"""The gamepad. The emulator has no MEP r4, so the reads of its ports in the SDK are replaced: IN A,(port) becomes
RST &30, which the ROM leaves to the user, and a routine there reads the value from RAM."""

import pytest
from calcu_testkit.session import MachineError

from conftest import BINARY, CPU, NONE, START, area

LEFT, RIGHT, UP, DOWN, TL, TR, SOUTH, EAST = 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80
WEST, NORTH, START_BUTTON = 0x0400, 0x0800, 0x4000      # the upper byte is on port &96
JOYSTICK, BUTTONS = 0x92, 0x96
IN_A, RST_30, NOP, LD_A = 0xDB, 0xF7, 0x00, 0x3E
USER_RST_30 = 0xF0D4        # RST &30 jumps here
VALUE = 0xD000              # free RAM: the state of the gamepad
CODE = BINARY.read_bytes()[-(area("_GSFINAL")[1] - START):]


def reads(moon, port):
    """Addresses where the function of the SDK reads the port. From the file: the module may be out of
    sight at the moment."""
    start = moon.address["_sdkReadGamepadButtons"]
    code = CODE[start - START:min(a for a in moon.address.values() if a > start) - START]
    return [start + n for n in range(len(code) - 1) if code[n:n + 2] == bytes([IN_A, port])]


def patch(moon, address, *code):
    """Writes into the program. While the ROM shows another bank in page 2 that fails."""
    for _ in range(100):
        try:
            moon.machine.poke(CPU, "memory", address, bytes(code))
            return
        except MachineError:
            moon.wait(0.0007)
    raise AssertionError("the module in slot 1 never comes into sight")


def attach(moon):
    """A gamepad at rest. The MEP r4 is taken as found."""
    moon.machine.poke(CPU, "memory", VALUE, bytes(1))
    moon.machine.poke(CPU, "memory", USER_RST_30, bytes([0x3A, VALUE & 0xFF, VALUE >> 8, 0xC9]))    # LD A,(VALUE); RET
    joystick, buttons = reads(moon, JOYSTICK), reads(moon, BUTTONS)
    assert len(joystick) == 1 and len(buttons) == 1
    for address in joystick:
        patch(moon, address, RST_30, NOP)
    moon.buttons = buttons[0]
    patch(moon, moon.buttons, LD_A, 0)
    return moon.put("_sdkGamepadFound", 1)


def hold(moon, buttons):
    moon.machine.poke(CPU, "memory", VALUE, bytes([buttons & 0xFF]))
    if buttons >> 8:
        patch(moon, moon.buttons, LD_A, buttons >> 8)
    return moon


def press(moon, buttons, seconds=0.5):
    hold(moon, buttons).wait(0.1)
    if buttons >> 8:
        patch(moon, moon.buttons, LD_A, 0)
    hold(moon, 0).wait(seconds)


def ends(moon, buttons):
    """The button stays down: to release it writes into the program, which is gone then."""
    return hold(moon, buttons).wait(1).basic_works()


def test_no_mep(title):
    assert title.get("_sdkGamepadFound") == 0


def to_station(title):
    """The screen after a drive has just come."""
    if not title.get("_sdkGamepadFound"):
        attach(title).level(1)
    title.put("arriving", 1).put("stationX", 0, 0).put("roverPos", 0, 2)
    for _ in range(100):
        if "Station" in title.wait(0.05).text[0]:
            return title
    raise AssertionError("no station")


@pytest.mark.parametrize("button", [SOUTH, TR, WEST, NORTH])
def test_title_picture_any_button(picture, button):
    press(attach(picture), button)
    assert "MOON ROVER" in picture.text[0]


@pytest.mark.parametrize("button", [EAST, TL, START_BUTTON])
def test_title_picture_back_ends(picture, button):
    assert ends(attach(picture), button)


@pytest.mark.parametrize("button", [LEFT, RIGHT, UP, DOWN])
def test_title_picture_ignores_directions(picture, button):
    press(attach(picture), button)
    assert "MOON ROVER" not in picture.text[0]


@pytest.mark.parametrize("button", [UP, DOWN, WEST, NORTH])
def test_choice_ignores_other_buttons(title, button):
    press(attach(title), button)
    assert "MOON ROVER" in title.text[0]


@pytest.mark.parametrize("button", [SOUTH, TR])
def test_station_screen_on(title, button):
    """Not in the first second: the player may still be firing."""
    to_station(title)
    press(title, button, 0.1)
    press(title, button, 0.1)
    assert "Station" in title.text[0]
    title.wait(1)
    assert "Station" in title.text[0]
    press(title, button, 1)
    assert "Station" not in title.text[0] and title.get("rovers") == 3


@pytest.mark.parametrize("button", [EAST, TL, START_BUTTON])
def test_station_screen_back(title, button):
    """Not in the first second: the player may still be jumping. Held it does not end the program."""
    to_station(title)
    press(title, button, 0.1)
    press(title, button, 0.1)
    assert "Station" in title.text[0]
    title.wait(1)
    assert "Station" in title.text[0]
    hold(title, button).wait(1.5)
    assert "MOON ROVER" in title.text[0]


@pytest.mark.parametrize("button", [SOUTH, EAST])
def test_station_screen_held_from_the_drive(title, button):
    """What is held does not count after the second either, before it was up."""
    hold(attach(title).level(1), button)
    to_station(title).wait(2.5)
    assert "Station" in title.text[0]
    hold(title, 0).wait(0.2)
    press(title, button)
    assert "Station" not in title.text[0]


@pytest.mark.parametrize("button", [SOUTH, EAST, START_BUTTON])
def test_station_screen_held_from_the_first_second(title, button):
    hold(to_station(title).wait(0.5), button).wait(2)
    assert "Station" in title.text[0]


@pytest.mark.parametrize("button", [UP, LEFT, RIGHT, WEST, NORTH])
def test_station_screen_ignores_other_buttons(title, button):
    to_station(title).wait(1.2)
    press(title, button)
    assert "Station" in title.text[0]


@pytest.mark.parametrize("button", [TR, SOUTH, WEST, NORTH])
def test_pause_any_button_goes_on(way, button):
    attach(way).keep().tap("p", 0.1)
    press(way, button, 0.1)
    assert "PAUSE" in way.text[0]
    way.wait(1)
    press(way, button)
    assert "PAUSE" not in way.text[0]


@pytest.mark.parametrize("button", [TL, EAST, START_BUTTON])
def test_pause_back(way, button):
    """Not in the first second. Held it does not end the program."""
    attach(way).keep().tap("p", 0.1)
    press(way, button, 0.1)
    assert "PAUSE" in way.text[0]
    way.wait(1)
    assert "PAUSE" in way.text[0]
    hold(way, button).wait(1.5)
    assert "MOON ROVER" in way.text[0]


def test_pause_ignores_up(way):
    attach(way).keep().tap("p", 1.2)
    press(way, UP)
    assert "PAUSE" in way.text[0]


def test_choice(title):
    attach(title)
    title.tap("g")                              # all levels
    press(title, RIGHT)
    assert title.get("level") == 1
    press(title, LEFT)
    assert title.get("level") == 0


def test_held_button_counts_once(title):
    attach(title).tap("g")
    hold(title, RIGHT).wait(1.5)
    assert title.get("level") == 1


@pytest.mark.parametrize("button", [EAST, TL, START_BUTTON])
def test_back_in_the_choice_ends(title, button):
    assert ends(attach(title), button)


def test_start_in_the_drive(way):
    """As BREAK. Held it counts once, pressed again it ends the program."""
    hold(attach(way), START_BUTTON).wait(1.5)
    assert "MOON ROVER" in way.text[0]
    patch(way, way.buttons, LD_A, 0)
    assert ends(way.wait(0.3), START_BUTTON)


@pytest.mark.parametrize("button", [SOUTH, TR])
def test_on_in_the_choice_starts(title, button):
    press(attach(title), button, 0.3)
    assert "MOON ROVER" not in title.text[0]
    assert title.get("rovers") == 3


def shot(moon):
    return moon.get("beamY") != NONE or moon.get("dashY") != NONE


@pytest.mark.parametrize("held", [SOUTH, TR])
def test_held_from_the_choice_does_not_shoot(title, held):
    """It shoots when it is pressed again, then also held."""
    attach(title).put("level", 0)
    hold(title, held)
    while title.word("stationX") != 1000:       # out of the station
        title.keep().wait(0.05)
        assert not shot(title)
    title.wait(0.5)
    assert not shot(title)
    hold(title, 0).wait(0.3)
    hold(title.keep(), held).wait(0.3)
    assert shot(title)
    for _ in range(40):                         # continuous fire: shots come again
        if not shot(title.wait(0.05)):
            break
    assert any(shot(title.wait(0.05)) for _ in range(40))


@pytest.mark.parametrize("button", [TL, EAST])
def test_jump(way, button):
    hold(attach(way).keep(), button).wait(0.3)
    assert way.get("jumping")


def test_jump_and_shoot_together(way):
    hold(attach(way).keep(), TL | TR).wait(0.3)
    assert way.get("jumping")
    assert way.get("beamY") != NONE or way.get("dashY") != NONE


def test_up_jumps_and_south_shoots(way):
    """Stick and one button are enough to play."""
    hold(attach(way).keep(), UP | SOUTH).wait(0.3)
    assert way.get("jumping")
    assert way.get("beamY") != NONE or way.get("dashY") != NONE


@pytest.mark.parametrize("button, sign", [(LEFT, -1), (RIGHT, 1)])
def test_brake_and_accelerate(way, button, sign):
    x = attach(way).keep().get("roverX")
    hold(way, button).wait(0.6)
    assert (way.get("roverX") - x) * sign > 0


def test_keys_and_gamepad_together(way):
    hold(attach(way).keep().down("space"), TL).wait(0.3)
    assert way.get("jumping")
    assert way.get("beamY") != NONE or way.get("dashY") != NONE
    way.up("space")
