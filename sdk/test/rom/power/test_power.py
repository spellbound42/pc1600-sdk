"""rom/power: APO, POCLOS."""

import pytest

from calcu_testkit import MachineError

RESUME = 0xFA08                         # &A5 × 4 while off: power-on without reset (#0,&07E6)
APO_CHECK = 0xF0CB                      # bank, address of the auto power-off check (TR 3.5.2 p.64)
KEYWK3 = 0xF07B                         # b2: OFF key disabled
RETURNED = 0xA5                         # ret[0] of a thunk that ran on after the call


@pytest.fixture(autouse=True)
def paused(agent):
    """A call that powers off leaves the machine running."""
    yield
    agent.machine.send("pause")


def off(agent, name, seconds=10):
    agent.start_call(name)
    agent.machine.send(f"wait {seconds}s")
    assert agent.calls == agent._before                 # no return while off


def power_on(agent):
    agent.machine.send("key break")


def test_apo_resumes_after_on(agent):
    off(agent, "APO")
    assert agent.peek(RESUME, 4) == bytes([0xA5] * 4)
    power_on(agent)
    agent.finish_call(timeout=10)
    returned, before, after = agent._ret()[:3]
    assert returned == RETURNED
    assert after == before                              # ports restored (#0,&0BBD)
    assert agent.peek(RESUME)[0] == 0x00                # signature cleared on resume


def test_apo_on_held(agent):
    """APO returns at once while BREAK/ON is held, port &1F b7 (#0,&0B67)."""
    agent.machine.send("key-down break")
    agent.idle(0.5)
    agent.call("APO")
    agent.machine.send("key-up break")
    assert agent.ret_byte == RETURNED
    assert agent.peek(RESUME, 4) != bytes([0xA5] * 4)


def test_apo_check_refuses(agent):
    """CF = 1 from the routine at &F0CB: no power-on without reset (#0,&0567), the call is lost."""
    refuse = agent.address("refuse")
    agent.poke(APO_CHECK, bytes([0, refuse & 0xFF, refuse >> 8]))
    off(agent, "APO", seconds=2)
    assert agent.peek(RESUME, 4) == bytes([0xA5] * 4)
    power_on(agent)
    with pytest.raises(MachineError):
        agent.finish_call(timeout=5)
    assert agent.peek(RESUME)[0] != 0xA5                # cleared by #0,&056D


def test_poclos_powers_off(agent):
    off(agent, "POCLOS", seconds=2)
    assert agent.peek(RESUME, 4) != bytes([0xA5] * 4)   # no resume signature
    power_on(agent)
    with pytest.raises(MachineError):
        agent.finish_call(timeout=5)


def test_poclos_off_key_disabled(agent):
    """POCLOS returns at once with b2 of &F07B set (#0,&101D)."""
    agent.poke(KEYWK3, bytes([agent.peek(KEYWK3)[0] | 0x04]))
    agent.call("POCLOS")
    assert agent.ret_byte == RETURNED
