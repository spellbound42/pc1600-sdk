"""util/controls: controls from keys and gamepad. The emulator has no gamepad, its ports are simulated."""

import pytest

from ports import SimulatedPorts

LEFT, RIGHT, UP, DOWN, TL, TR, SOUTH, EAST = (1 << n for n in range(8))
EXTRA1, EXTRA2, WEST, NORTH, EXTRA3, EXTRA4, START, EXTRA5 = (1 << n for n in range(8, 16))
KEYS, OTHER_KEYS, NO_KEYS = 0, 1, 2           # tables of the stub
JOYSTICK, BUTTONS = 0x92, 0x96
KEY_NONE, KEY_LEFT, KEY_ENTER, KEY_BREAK = 0x00, 0x08, 0x0D, 0x0E
SCAN = 0.1
TICK = 1 / 64
BOTH = pytest.mark.parametrize("poll", ["sdkPollControls", "sdkPollControlsFull"])


@pytest.fixture(autouse=True)
def paused(agent):
    """A call that does not return leaves the machine running."""
    yield
    agent.machine.send("pause")


def controls(agent):
    return tuple(int.from_bytes(agent.peek(agent.address(name), 2), "little")
                 for name in ("sdkControlsHeld", "sdkControlsDown"))


def begin(agent, table=KEYS, poll="sdkPollControls"):
    """The controls started and polled once with nothing down."""
    agent.call("sdkStartControls", "B", table)
    agent.call("sdkClearControls")
    agent.call(poll)
    assert controls(agent) == (0, 0)


def frame(agent, poll="sdkPollControls"):
    agent.call("sdkClearControls")
    agent.call(poll)
    return controls(agent)


def down(agent, *keys):
    for key in keys:
        agent.machine.send(f"key-down {key}")


def up(agent, *keys):
    for key in keys:
        agent.machine.send(f"key-up {key}")


class Pad:
    """The simulated gamepad, found by the SDK. The ticks run."""

    def __init__(self, agent):
        agent.call("sdkStartTicks")
        self.ports = SimulatedPorts(agent, "sdkPollControls", "_sdkReadGamepadButtons")
        self.press()
        agent.poke(agent.address("_sdkGamepadFound"), b"\x01")

    def press(self, joystick=0, buttons=0):
        self.ports.set(JOYSTICK, joystick)
        self.ports.set(BUTTONS, buttons)


# ── keys ───────────────────────────────────────────────────────────────

@BOTH
@pytest.mark.parametrize("key,control", [
    ("s", EXTRA1), ("4", LEFT), ("7", UP), ("enter", TL), ("space", TL), ("6", RIGHT), ("break", EAST),
    ("1", START | EXTRA5), ("a", 0)])
def test_key_works_its_controls(agent, poll, key, control):
    begin(agent, poll=poll)
    down(agent, key)
    assert frame(agent, poll) == (control, control)
    assert frame(agent, poll) == (control, 0)  # held, not down again
    up(agent, key)
    assert frame(agent, poll) == (0, 0)


def test_several_keys_at_once(agent):
    """Also two of one strobe, and BREAK."""
    begin(agent)
    down(agent, "4", "7", "space", "break")
    assert frame(agent) == (LEFT | UP | TL | EAST,) * 2


def test_second_key_of_a_held_control_is_not_new(agent):
    begin(agent)
    down(agent, "enter")
    frame(agent)
    down(agent, "space")
    assert frame(agent) == (TL, 0)
    up(agent, "enter")
    assert frame(agent) == (TL, 0)


def test_what_is_down_at_the_start_is_not_new(agent):
    down(agent, "space")
    agent.call("sdkStartControls", "B", KEYS)
    assert frame(agent) == (TL, 0)
    down(agent, "4")
    assert frame(agent) == (TL | LEFT, LEFT)
    up(agent, "space")
    frame(agent)
    down(agent, "space")
    assert frame(agent) == (TL | LEFT, TL)


def test_polls_of_a_frame_add_up(agent):
    """A short press between two frames counts, held and down stay until sdkClearControls."""
    begin(agent)
    agent.call("sdkClearControls")
    down(agent, "space")
    agent.call("sdkPollControls")
    up(agent, "space")
    down(agent, "4")
    agent.call("sdkPollControls")
    up(agent, "4")
    agent.call("sdkPollControls")
    assert controls(agent) == (TL | LEFT, TL | LEFT)
    agent.call("sdkClearControls")
    assert controls(agent) == (0, 0)


def test_start_takes_another_table(agent):
    begin(agent)
    begin(agent, OTHER_KEYS)
    down(agent, "4", "space")
    assert frame(agent) == (NORTH, NORTH)


def test_empty_table(agent):
    begin(agent, NO_KEYS)
    down(agent, "4")
    assert frame(agent) == (0, 0)


# ── gamepad ────────────────────────────────────────────────────────────

@pytest.mark.parametrize("bit", range(8))
@BOTH
def test_joystick_port_is_the_lower_byte(agent, poll, bit):
    pad = Pad(agent)
    begin(agent, NO_KEYS, poll)
    pad.press(1 << bit)
    assert frame(agent, poll) == (1 << bit, 1 << bit)
    assert frame(agent, poll) == (1 << bit, 0)


@pytest.mark.parametrize("port,button", [
    (0x01, 0), (0x02, 0), (0x04, WEST), (0x08, NORTH), (0x10, 0), (0x20, 0), (0x40, START), (0x80, 0)])
def test_buttons_port_only_with_full(agent, port, button):
    """The buttons that are in the joystick port too do not press CTL_EXTRA."""
    pad = Pad(agent)
    begin(agent, NO_KEYS, "sdkPollControlsFull")
    pad.press(0, port)
    assert frame(agent, "sdkPollControls") == (0, 0)
    assert frame(agent, "sdkPollControlsFull") == (button, button)


def test_keys_and_gamepad_together(agent):
    pad = Pad(agent)
    begin(agent)
    pad.press(SOUTH | TL)
    down(agent, "4", "space")
    assert frame(agent) == (SOUTH | TL | LEFT,) * 2


def test_no_port_is_read_without_detection(agent):
    pad = Pad(agent)
    agent.poke(agent.address("_sdkGamepadFound"), b"\x00")
    pad.press(0xFF, 0xFF)
    begin(agent, KEYS)
    assert frame(agent, "sdkPollControlsFull") == (0, 0)


# ── sdkWaitInput: waits without a limit, what is held does not count ────

ANY, LISTED = 0, 1                            # keys of the stub: NULL, a list of ENTER and B
NO_BUTTONS, MENU, EMPTY = 0, 1, 2             # buttons of the stub: NULL, a table, an empty table
NO_LIMIT = 255


def wait(agent, seconds=0.3):
    agent.machine.send(f"wait {seconds}s")


def waiting(agent):
    return agent.calls == agent._before


def start_menu(agent, buttons=MENU, keys=ANY, ticks=NO_LIMIT):
    agent.start_call("sdkWaitInput", "BBBB", keys, buttons, 1, ticks)
    wait(agent)


@pytest.mark.parametrize("key,code", [("a", 0x41), ("enter", KEY_ENTER), ("break", KEY_BREAK), ("left", KEY_LEFT)])
@pytest.mark.parametrize("buttons", [NO_BUTTONS, EMPTY])
def test_wait_returns_any_key(agent, buttons, key, code):
    start_menu(agent, buttons)
    assert waiting(agent)
    down(agent, key)
    agent.finish_call()
    assert agent.ret_byte == code
    agent.call("sdkGetKeyDown")
    assert agent.ret_byte == KEY_NONE         # the key counted already


@pytest.mark.parametrize("joystick,buttons,code", [
    (SOUTH, 0x01, KEY_ENTER), (TL, 0x10, KEY_ENTER), (LEFT, 0, KEY_LEFT), (0, 0x40, ord("S")),
    (LEFT | SOUTH, 0, KEY_ENTER)])            # the first entry wins
def test_wait_translates_buttons(agent, joystick, buttons, code):
    pad = Pad(agent)
    start_menu(agent)
    assert waiting(agent)
    pad.press(joystick, buttons)
    agent.finish_call()
    assert agent.ret_byte == code


def test_wait_ignores_buttons_without_entry(agent):
    pad = Pad(agent)
    start_menu(agent)
    pad.press(EAST | UP, 0x08)
    wait(agent)
    assert waiting(agent)
    down(agent, "a")
    agent.finish_call()
    assert agent.ret_byte == 0x41


def test_wait_needs_the_release_of_a_button(agent):
    pad = Pad(agent)
    pad.press(SOUTH, 0x01)
    start_menu(agent)
    assert waiting(agent)
    pad.press()
    wait(agent)
    assert waiting(agent)
    pad.press(SOUTH, 0x01)
    agent.finish_call()
    assert agent.ret_byte == KEY_ENTER


def test_wait_needs_the_release_of_a_key(agent):
    down(agent, "a")
    agent.idle(SCAN)
    start_menu(agent)
    assert waiting(agent)
    up(agent, "a")
    wait(agent)
    assert waiting(agent)
    down(agent, "a")
    agent.finish_call()
    assert agent.ret_byte == 0x41


def test_wait_a_button_pressed_before_the_call_does_not_count(agent):
    """Also when all buttons were up before it."""
    pad = Pad(agent)
    assert look(agent) == KEY_NONE
    pad.press(LEFT)
    start_menu(agent)
    assert waiting(agent)
    pad.press()
    wait(agent)
    pad.press(LEFT)
    agent.finish_call()
    assert agent.ret_byte == KEY_LEFT


def test_wait_returns_a_key_while_a_button_is_held(agent):
    pad = Pad(agent)
    pad.press(SOUTH, 0x01)
    start_menu(agent)
    down(agent, "a")
    agent.finish_call()
    assert agent.ret_byte == 0x41


def test_wait_without_a_limit_goes_on_after_all_ticks(agent):
    """Also when sdkTicks has gone round once."""
    Pad(agent)
    start_menu(agent)
    wait(agent, 260 * TICK)
    assert waiting(agent)


def test_wait_without_buttons_ignores_the_gamepad(agent):
    pad = Pad(agent)
    start_menu(agent, NO_BUTTONS)
    pad.press(SOUTH, 0x01)
    wait(agent)
    assert waiting(agent)


@pytest.mark.parametrize("key,code", [("enter", KEY_ENTER), ("b", ord("B"))])
def test_list_returns_its_keys(agent, key, code):
    start_menu(agent, keys=LISTED)
    down(agent, key)
    agent.finish_call()
    assert agent.ret_byte == code


@pytest.mark.parametrize("key", ["a", "s", "space", "break"])
def test_list_ignores_other_keys(agent, key):
    """BREAK too, and S, which a button stands for."""
    start_menu(agent, keys=LISTED)
    down(agent, key)
    wait(agent)
    assert waiting(agent)
    up(agent, key)
    wait(agent)
    down(agent, "enter")
    agent.finish_call()
    assert agent.ret_byte == KEY_ENTER


def test_list_does_not_limit_the_buttons(agent):
    pad = Pad(agent)
    start_menu(agent, keys=LISTED)
    pad.press(0, 0x40)
    agent.finish_call()
    assert agent.ret_byte == ord("S")


def test_ignored_input_does_not_prolong_the_time(agent):
    pad = Pad(agent)
    start_menu(agent, keys=LISTED, ticks=32)  # 0.5 s, 0.3 s are over
    down(agent, "a")
    pad.press(EAST, 0x02)
    assert seconds_of(agent) <= 0.25
    agent.finish_call()
    assert agent.ret_byte == KEY_NONE


def test_held_input_does_not_prolong_the_time(agent):
    pad = Pad(agent)
    down(agent, "a")
    pad.press(SOUTH, 0x01)
    start_menu(agent, ticks=32)
    assert seconds_of(agent) <= 0.25
    agent.finish_call()
    assert agent.ret_byte == KEY_NONE


@pytest.mark.parametrize("ignore,latch", [(1, 0), (0, 1)])
def test_ignoring_what_is_held_clears_the_break_latch(agent, ignore, latch):
    Pad(agent)
    down(agent, "break")
    agent.idle(SCAN)
    up(agent, "break")
    agent.idle(SCAN)
    agent.call("sdkWaitInput", "BBBB", ANY, MENU, ignore, 0)
    assert agent.ret_byte == KEY_NONE
    agent.call("BREAKCHK")
    assert agent.ret_byte == latch


# ── sdkWaitInput: short waits in a loop, what went down since the last one counts ──

def look(agent):
    """One look."""
    agent.call("sdkWaitInput", "BBBB", ANY, MENU, 0, 0)
    return agent.ret_byte


def start_down(agent, ticks=254):
    agent.start_call("sdkWaitInput", "BBBB", ANY, MENU, 0, ticks)
    wait(agent)


def test_down_times_out(agent):
    Pad(agent)
    start_down(agent, 32)                     # 0.5 s
    assert waiting(agent)
    wait(agent, 0.4)
    assert not waiting(agent)
    agent.finish_call()
    assert agent.ret_byte == KEY_NONE


@pytest.mark.parametrize("joystick,buttons,code", [
    (SOUTH, 0x01, KEY_ENTER), (LEFT, 0, KEY_LEFT), (0, 0x40, ord("S")), (LEFT | SOUTH, 0, KEY_ENTER)])
def test_down_returns_a_button(agent, joystick, buttons, code):
    pad = Pad(agent)
    start_down(agent)
    assert waiting(agent)
    pad.press(joystick, buttons)
    agent.finish_call()
    assert agent.ret_byte == code


def test_down_returns_a_key(agent):
    Pad(agent)
    start_down(agent)
    down(agent, "a")
    agent.finish_call()
    assert agent.ret_byte == 0x41
    assert look(agent) == KEY_NONE            # held: it counted already


def test_down_works_without_a_gamepad(agent):
    assert look(agent) == KEY_NONE
    down(agent, "a")
    agent.idle(SCAN)
    assert look(agent) == 0x41


def test_down_counts_a_button_once_after_all_were_up(agent):
    pad = Pad(agent)
    pad.press(SOUTH, 0x01)
    assert look(agent) == KEY_NONE            # held from before the first look
    pad.press()
    assert look(agent) == KEY_NONE
    pad.press(SOUTH, 0x01)
    assert look(agent) == KEY_ENTER
    assert look(agent) == KEY_NONE
    pad.press(LEFT)                           # no look saw all of them up
    assert look(agent) == KEY_NONE
    pad.press()
    assert look(agent) == KEY_NONE
    pad.press(LEFT)
    assert look(agent) == KEY_LEFT


def test_down_a_press_after_a_rest_counts_at_once(agent):
    pad = Pad(agent)
    assert look(agent) == KEY_NONE
    pad.press(LEFT)
    assert look(agent) == KEY_LEFT            # the first look, no delay


def test_down_ignores_buttons_without_entry(agent):
    pad = Pad(agent)
    assert look(agent) == KEY_NONE
    pad.press(EAST | UP, 0x08)
    assert look(agent) == KEY_NONE
    pad.press(EAST | UP | LEFT, 0x08)         # they do not use up the press of the others
    assert look(agent) == KEY_LEFT


def test_the_button_that_ended_a_wait_does_not_count_in_the_next(agent):
    pad = Pad(agent)
    assert look(agent) == KEY_NONE
    start_menu(agent)
    pad.press(LEFT)
    agent.finish_call()
    assert agent.ret_byte == KEY_LEFT
    assert look(agent) == KEY_NONE
    pad.press()
    assert look(agent) == KEY_NONE
    pad.press(LEFT)
    assert look(agent) == KEY_LEFT


# ── sdkWaitGamepadHeld ──────────────────────────────────────────────────

def start_held(agent, ticks, buttons=LEFT):
    agent.start_call("sdkWaitGamepadHeld", "HB", buttons, ticks)


def seconds_of(agent, limit=1.0, step=0.002):
    """Machine time until the call has returned."""
    for n in range(int(limit / step)):
        if not waiting(agent):
            return n * step
        wait(agent, step)
    raise AssertionError("still waiting")


@pytest.mark.parametrize("ticks", [10, 20])
def test_held_is_true_after_the_time(agent, ticks):
    pad = Pad(agent)
    pad.press(LEFT | UP)
    start_held(agent, ticks)
    assert (ticks - 1.2) * TICK <= seconds_of(agent) <= (ticks + 0.5) * TICK
    agent.finish_call()
    assert agent.ret_byte == 1


@pytest.mark.parametrize("others", [0, UP])
def test_held_is_false_soon_after_the_release(agent, others):
    pad = Pad(agent)
    pad.press(LEFT | others)
    start_held(agent, 100)
    wait(agent, 0.2)
    assert waiting(agent)
    pad.press(others)
    assert seconds_of(agent) <= 0.004
    agent.finish_call()
    assert agent.ret_byte == 0


def test_held_the_time_ends_in_a_release(agent):
    """Released just before the time is over: no repetition."""
    pad = Pad(agent)
    pad.press(LEFT)
    start_held(agent, 20)
    wait(agent, 0.289)                       # 18.5 ticks
    pad.press()
    agent.finish_call()
    assert agent.ret_byte == 0


def test_held_is_false_at_once_without_a_button(agent):
    pad = Pad(agent)
    assert look(agent) == KEY_NONE
    start_held(agent, 100)
    assert seconds_of(agent) <= 0.004
    agent.finish_call()
    assert agent.ret_byte == 0


def test_held_the_release_counts_for_the_next_function(agent):
    pad = Pad(agent)
    pad.press(LEFT)
    start_held(agent, 100)
    wait(agent, 0.1)
    pad.press()
    agent.finish_call()
    assert look(agent) == KEY_NONE
    pad.press(LEFT)
    assert look(agent) == KEY_LEFT


def test_held_a_button_does_not_count_as_new_afterwards(agent):
    pad = Pad(agent)
    assert look(agent) == KEY_NONE
    pad.press(LEFT)
    agent.call("sdkWaitGamepadHeld", "HB", LEFT, 5)
    assert agent.ret_byte == 1
    assert look(agent) == KEY_NONE


def test_held_without_a_gamepad(agent):
    agent.call("sdkStartTicks")
    agent.call("sdkWaitGamepadHeld", "HB", LEFT, 100)
    assert agent.ret_byte == 0
