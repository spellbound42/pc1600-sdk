"""util/timer: the tick counter on user interrupt 2 (1/64 s)."""

import pytest

MASK, BANK, ADDR = 0xF0B7, 0xF0BC, 0xF0BD     # USRINT2_MASK, USRINT2_BANK, USRINT2_ADDR
ON = 0x80                                     # USRINT2_ON


def ticks(agent):
    return agent.peek(agent.address("sdkTicks"))[0]


def vector(agent):
    return agent.peek(MASK)[0], agent.peek(BANK)[0], agent.peek(ADDR, 2)


def test_ticks_count_64_per_second(agent):
    agent.call("sdkStartTicks")
    start = ticks(agent)
    agent.idle(1.0)
    assert 62 <= (ticks(agent) - start) & 0xFF <= 66


def test_ticks_stand_still_without_start(agent):
    start = ticks(agent)
    agent.idle(0.5)
    assert ticks(agent) == start


def test_start_sets_the_vector(agent):
    agent.call("sdkStartTicks")
    mask, bank, addr = vector(agent)
    assert mask & ON
    assert bank == 0xC0                       # bank 0, USRINT_ACTIVE
    assert int.from_bytes(addr, "little") == agent.address("_sdkTick")


@pytest.mark.parametrize("mask", [0x00, 0x05, 0x85])
def test_stop_restores_the_vector(agent, mask):
    """Start keeps the other bits of the mask, stop restores mask, bank and address."""
    agent.poke(BANK, bytes([0x12]))
    agent.poke(ADDR, bytes([0x34, 0x56]))
    agent.poke(MASK, bytes([mask & 0x7F]))    # off while the vector is not valid
    before = (mask & 0x7F, 0x12, bytes([0x34, 0x56]))
    agent.call("sdkStartTicks")
    assert agent.peek(MASK)[0] == mask & 0x7F | ON
    agent.call("sdkStopTicks")
    assert vector(agent) == before


def test_stop_stops_the_count(agent):
    agent.call("sdkStartTicks")
    agent.idle(0.2)
    agent.call("sdkStopTicks")
    stopped = ticks(agent)
    agent.idle(0.5)
    assert ticks(agent) == stopped


def test_restart_counts_on(agent):
    agent.call("sdkStartTicks")
    agent.idle(0.25)
    agent.call("sdkStopTicks")
    stopped = ticks(agent)
    assert stopped > 0
    agent.call("sdkStartTicks")
    agent.idle(0.25)
    assert ticks(agent) > stopped


# ── frames ─────────────────────────────────────────────────────────────

def frame_ticks(agent):
    return agent.call("sdkReadFrameTicks").ret_byte


def test_frame_counts_the_ticks_since_its_begin(agent):
    agent.call("sdkStartTicks")
    agent.idle(0.3)                           # ticks before the frame do not count
    agent.call("sdkStartFrame")
    assert frame_ticks(agent) <= 1
    agent.idle(0.5)
    assert 31 <= frame_ticks(agent) <= 34


def test_next_frame_begins_at_zero(agent):
    agent.call("sdkStartTicks")
    agent.call("sdkStartFrame")
    agent.idle(0.3)
    agent.call("sdkStartFrame")
    assert frame_ticks(agent) <= 1


@pytest.mark.parametrize("start,now,expected", [(10, 10, 0), (10, 16, 6), (250, 4, 10), (1, 0, 255)])
def test_frame_ticks_across_the_wrap(agent, start, now, expected):
    """The ticks do not run: sdkTicks is set by hand."""
    agent.poke(agent.address("sdkTicks"), bytes([start]))
    agent.call("sdkStartFrame")
    agent.poke(agent.address("sdkTicks"), bytes([now]))
    assert frame_ticks(agent) == expected
    assert ticks(agent) == now                # reading changes nothing
