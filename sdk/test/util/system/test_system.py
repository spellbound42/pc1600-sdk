"""util/system: called in direct mode."""

CURLINE = 0xF89C


def test_direct_mode(agent):
    assert agent.peek(CURLINE, 2) == bytes(2)
    agent.call("sdkIsDirectMode")
    assert agent.ret_bool


def test_direct_mode_curline(agent):
    agent.poke(CURLINE, bytes([0x00, 0x0A]))
    agent.call("sdkIsDirectMode")
    assert not agent.ret_bool


PTRG = 0xF04E


def available(agent, ptrg=None):
    """sdkReadAvailableRAM with PTRG set to ptrg, if given. Result: size, start."""
    if ptrg is not None:
        agent.poke(PTRG, ptrg.to_bytes(2, "little"))
    agent.call("sdkReadAvailableRAM")
    return agent.ret_word, int.from_bytes(agent.buf(2), "little")


def test_available_ram_up_to_ptrg(agent):
    ptrg = int.from_bytes(agent.peek(PTRG, 2), "little")
    size, start = available(agent)
    assert start == agent.address("pc1600_dataEnd")
    assert start > agent.buf_address            # behind the data of the stub
    assert start + size == ptrg


def test_available_ram_follows_ptrg(agent):
    _, start = available(agent)
    assert available(agent, start + 0x123) == (0x123, start)


def test_available_ram_none(agent):
    _, start = available(agent)
    assert available(agent, start) == (0, start)
    assert available(agent, start - 1) == (0, start)
