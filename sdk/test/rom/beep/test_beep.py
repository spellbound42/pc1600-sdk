"""rom/beep: durations in machine time, BREAK, the buzzer bits of port &18.

The emulator generates no tone; the buzzer is seen in the writes to port &18 (b7 the tone, b6 = 0
blocks the buzzer) and in the time a call takes.
"""

import pytest

from sdkcall import CPU

MODEF = 0xF86B                          # b0 BEEP OFF
BUZ_TONE, BUZ_ENABLE = 0x80, 0x40       # port &18
BREAK_LATCH_TIME = 0.1


def freq(tone):
    return 1300000 / (166 + 22 * tone)


def port18(agent):
    return agent.machine.peek(CPU, "io-written", 0x18, 1)[0]


def latch_break(agent):
    """BREAK down and up while the agent idles: the latch (port &1B b1) stays set."""
    agent.machine.send("key-down break")
    agent.idle(BREAK_LATCH_TIME)
    agent.machine.send("key-up break")
    agent.idle(BREAK_LATCH_TIME)


# ── durations ──────────────────────────────────────────────────────────

@pytest.mark.parametrize("tone,duration", [(0, 7831), (0, 783), (10, 3421), (255, 200)])
def test_sout_duration(agent, tone, duration):
    agent.call("SOUT", "BH", tone, duration)
    assert agent.ret_bool is False
    assert agent.seconds == pytest.approx(duration / freq(tone), rel=0.05)


def test_bout_count_and_pause(agent):
    """[ROM] #3a,5E96: BOUT waits 6/64 s between the beeps."""
    agent.call("BOUT", "BHH", 0, 783, 3)
    assert agent.ret_bool is False
    assert agent.seconds == pytest.approx(3 * 783 / freq(0) + 2 * 6 / 64, rel=0.05)


def test_bout_count_0(agent):
    agent.call("BOUT", "BHH", 0, 7831, 0)
    assert agent.ret_bool is False
    assert agent.seconds < 0.01


@pytest.mark.parametrize("time", [1, 64, 160])
def test_swait(agent, time):
    agent.call("SWAIT", "H", time)
    assert agent.ret_bool is False
    assert agent.seconds == pytest.approx(time / 64, abs=1 / 64)


def test_swait_0(agent):
    agent.call("SWAIT", "H", 0)
    assert agent.ret_bool is False
    assert agent.seconds < 0.01


# ── BREAK ──────────────────────────────────────────────────────────────

@pytest.mark.parametrize("name,fmt,args", [
    ("SOUT", "BH", (0, 7831)),
    ("BOUT", "BHH", (0, 7831, 3)),
    ("SWAIT", "H", (640,)),
])
def test_break(agent, name, fmt, args):
    latch_break(agent)
    agent.call(name, fmt, *args)
    assert agent.ret_bool is True
    assert agent.seconds < 0.05


# ── BEEP ON/OFF and the buzzer bits ────────────────────────────────────

def test_bonoff(agent):
    agent.call("BONOFF", "B", 1)
    assert agent.peek(MODEF)[0] & 0x01
    assert port18(agent) & BUZ_ENABLE == 0
    agent.call("BONOFF", "B", 0)
    assert agent.peek(MODEF)[0] & 0x01 == 0
    assert port18(agent) & BUZ_ENABLE


def test_bon(agent):
    agent.call("BONOFF", "B", 1)
    agent.call("BON")
    assert agent.peek(MODEF)[0] & 0x01 == 0
    assert port18(agent) & BUZ_ENABLE


def test_buzon_keeps_beep_off(agent):
    """[ROM] #3a,5F39: sets b7 and b6 of port &18, then BONOFF applies BEEP OFF again."""
    agent.call("BONOFF", "B", 1)
    agent.call("BUZON")
    assert agent.peek(MODEF)[0] & 0x01
    assert port18(agent) & BUZ_ENABLE == 0


def test_sout_keeps_beep_off(agent):
    """[ROM] #3a,5EB9: SOUT only toggles b7, BEEP OFF (b6 = 0) stays and the call takes its time."""
    agent.call("BONOFF", "B", 1)
    agent.call("SOUT", "BH", 0, 783)
    assert port18(agent) & BUZ_ENABLE == 0
    assert agent.seconds == pytest.approx(783 / freq(0), rel=0.05)
