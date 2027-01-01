"""game/frame: pace, sound and controls at the end of a frame."""

import pytest

from ports import SimulatedPorts

LEFT, SOUTH, START = 0x0001, 0x0040, 0x4000
TICK = 1 / 64
PIECE = 0.06                                # seconds, of the sound of the stub
SHORT = 0.02                                # a call that waits for nothing


@pytest.fixture(autouse=True)
def frame(agent):
    """The first frame has begun, nothing was down."""
    agent.call("sdkStartTicks")
    agent.call("sdkStartControls")
    agent.call("sdkFinishFrame", "B", 0)
    agent.call("sdkClearControls")
    yield
    agent.machine.send("pause")             # a call that does not return leaves the machine running


def ticks(agent):
    return agent.peek(agent.address("sdkTicks"))[0]


def controls(agent):
    return tuple(int.from_bytes(agent.peek(agent.address(name), 2), "little")
                 for name in ("sdkControlsHeld", "sdkControlsDown"))


def wait(agent, seconds):
    agent.machine.send(f"wait {seconds}s")


# ── pace ───────────────────────────────────────────────────────────────

@pytest.mark.parametrize("length", [1, 6, 64, 200])
@pytest.mark.parametrize("start", [0, 250])
def test_frame_lasts_its_ticks(agent, length, start):
    """Also across the wrap of sdkTicks."""
    agent.poke(agent.address("sdkTicks"), bytes([start]))
    agent.call("sdkStartFrame")
    agent.call("sdkFinishFrame", "B", length)
    assert (ticks(agent) - start) & 0xFF == length
    assert (length - 1) * TICK - 0.005 <= agent.seconds <= length * TICK + 0.005


def test_time_since_the_begin_of_the_frame_counts(agent):
    agent.call("sdkStartFrame")
    start = ticks(agent)
    agent.idle(0.07)
    agent.call("sdkFinishFrame", "B", 10)
    assert (ticks(agent) - start) & 0xFF == 10


def test_frames_follow_without_a_gap(agent):
    agent.call("sdkStartFrame")
    start = ticks(agent)
    for _ in range(5):
        agent.call("sdkFinishFrame", "B", 6)
    assert (ticks(agent) - start) & 0xFF == 30


def test_late_frame_is_not_caught_up(agent):
    agent.call("sdkStartFrame")
    agent.idle(20 * TICK)
    agent.call("sdkFinishFrame", "B", 6)
    assert agent.seconds < SHORT
    assert agent.call("sdkReadFrameTicks").ret_byte <= 1
    agent.call("sdkFinishFrame", "B", 6)
    assert agent.seconds > 4 * TICK


# ── sound ──────────────────────────────────────────────────────────────

def test_one_piece_per_frame(agent):
    """The sound of two pieces, in frames that do not wait."""
    agent.call("startSound")
    seconds = [agent.call("sdkFinishFrame", "B", 0).seconds for _ in range(4)]
    assert seconds[:2] == pytest.approx([PIECE] * 2, abs=0.01)
    assert max(seconds[2:]) < SHORT


def test_sound_is_a_part_of_the_frame(agent):
    agent.call("startSound")
    agent.call("sdkStartFrame")
    start = ticks(agent)
    agent.call("sdkFinishFrame", "B", 10)
    assert (ticks(agent) - start) & 0xFF == 10


# ── buttons ────────────────────────────────────────────────────────────

def test_short_press_in_the_rest_of_the_frame(agent):
    agent.call("sdkStartFrame")
    agent.start_call("sdkFinishFrame", "B", 20)
    wait(agent, 0.05)
    agent.machine.send("key-down 4")
    wait(agent, 0.05)
    agent.machine.send("key-up 4")
    agent.finish_call()
    assert controls(agent) == (LEFT, LEFT)


def test_press_before_the_sound(agent):
    """Released while the sound plays."""
    agent.machine.send("key-down 4")
    agent.idle(0.02)
    agent.call("startSound")
    agent.start_call("sdkFinishFrame", "B", 0)
    wait(agent, PIECE / 2)
    agent.machine.send("key-up 4")
    agent.finish_call()
    assert controls(agent) == (LEFT, LEFT)


def test_press_during_the_sound(agent):
    """A late frame polls after the sound as well."""
    agent.call("startSound")
    agent.start_call("sdkFinishFrame", "B", 0)
    wait(agent, PIECE / 2)
    agent.machine.send("key-down space")
    agent.finish_call()
    assert controls(agent) == (SOUTH, SOUTH)


def test_buttons_add_up_until_they_are_cleared(agent):
    agent.machine.send("key-down 4")
    agent.idle(0.02)
    agent.call("sdkFinishFrame", "B", 2)
    agent.machine.send("key-up 4")
    agent.machine.send("key-down space")
    agent.idle(0.02)
    agent.call("sdkFinishFrame", "B", 2)
    assert controls(agent) == (LEFT | SOUTH, LEFT | SOUTH)
    agent.call("sdkClearControls")
    agent.call("sdkFinishFrame", "B", 2)
    assert controls(agent) == (SOUTH, 0)     # held, not down again


def test_start_of_the_gamepad_counts_and_is_new_only_once(agent):
    """Start is not in the port of the joystick. Several polls in each frame."""
    ports = SimulatedPorts(agent, "_sdkReadGamepadButtons")
    ports.set(0x92, 0)
    ports.set(0x96, 0x40)
    agent.poke(agent.address("_sdkGamepadFound"), b"\x01")
    agent.call("sdkFinishFrame", "B", 2)
    assert controls(agent) == (START, START)
    for _ in range(2):
        agent.call("sdkClearControls")
        agent.call("sdkFinishFrame", "B", 2)
        assert controls(agent) == (START, 0)
