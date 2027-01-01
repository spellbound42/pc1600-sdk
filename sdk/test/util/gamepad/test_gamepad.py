"""util/gamepad: detection and reading. The emulator has no gamepad, its ports are simulated."""

import pytest

from ports import SimulatedPorts

JOYSTICK, LEFT, RIGHT, TRIGGERS, BUTTONS, DPAD, CHECK, VERSION = 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x9E, 0x9F
AT_REST = [0, 8, 8, 8, 8, 0, 0, 0, 0]         # joystick, leftX/Y, rightX/Y, tl2, tr2, buttons, dpad


def detect(agent, check, version):
    """check: the answers to &5A and &A5."""
    ports = SimulatedPorts(agent, "sdkDetectGamepad")
    ports.set(CHECK, *check)
    ports.set(VERSION, version)
    agent.call("sdkDetectGamepad")
    return agent.ret_bool


def read(agent):
    agent.set_buf(b"\xEE" * 16)
    agent.call("sdkReadGamepad")
    state = agent.buf(16)
    assert state[9:] == b"\xEE" * 7           # nothing written behind the structure
    return list(state[:9])


def simulate_state(agent):
    ports = SimulatedPorts(agent, "sdkReadGamepad")
    for port, value in ((JOYSTICK, 0x51), (LEFT, 0xF1), (RIGHT, 0x2E), (TRIGGERS, 0xA3), (BUTTONS, 0x4C), (DPAD, 0x09)):
        ports.set(port, value)


def test_no_module(agent):
    """The bare emulator: nothing answers at the ports."""
    agent.call("sdkDetectGamepad")
    assert agent.ret_bool is False
    assert read(agent) == AT_REST


@pytest.mark.parametrize("check,version,found", [
    ((0xA5, 0x5A), 0x71, True),
    ((0xA5, 0x5A), 0x80, True),
    ((0xA5, 0x5A), 0x70, False),              # older software
    ((0x5A, 0xA5), 0x71, False),              # gives the value itself
    ((0xA5, 0xA5), 0x71, False),              # a fixed value
    ((0xFF, 0xFF), 0xFF, False),              # open port
])
def test_detect(agent, check, version, found):
    assert detect(agent, check, version) is found


def test_read_all_ports(agent):
    assert detect(agent, (0xA5, 0x5A), 0x71)
    simulate_state(agent)
    assert read(agent) == [0x51, 0x1, 0xF, 0xE, 0x2, 0x3, 0xA, 0x4C, 0x09]


def test_ports_are_not_read_without_detection(agent):
    simulate_state(agent)
    assert read(agent) == AT_REST


def test_a_later_failed_detection_counts(agent):
    ports = SimulatedPorts(agent, "sdkDetectGamepad")
    ports.set(CHECK, 0xA5, 0x5A)
    ports.set(VERSION, 0x71)
    simulate_state(agent)
    agent.call("sdkDetectGamepad")
    assert read(agent) != AT_REST
    ports.set(CHECK, 0xFF)
    agent.call("sdkDetectGamepad")
    assert agent.ret_bool is False
    assert read(agent) == AT_REST
