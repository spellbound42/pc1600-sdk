"""util/timer: the tick handler of a program in the RAM module in slot 1."""

import pytest

MACHINE = {"slot_1": "CE-161"}
ADDR = 0xF0BD                                 # USRINT2_ADDR
HANDLER, SIZE = 0x9000, 8                     # a place in the module, the length of _sdkTick


@pytest.mark.parametrize("bank", [0, 6])
def test_handler_in_slot_1(agent, bank):
    """The ROM selects bank 0 for the handler, also while page 2 shows another bank, and restores that."""
    agent.call("sdkSelectBank", "BB", 2, 0)
    code = agent.peek(agent.address("_sdkTick"), SIZE)
    assert code[-1] == 0xC9                   # RET
    agent.poke(HANDLER, code)
    assert agent.peek(HANDLER, SIZE) == code
    agent.call("sdkStartTicks")
    agent.poke(ADDR, HANDLER.to_bytes(2, "little"))
    agent.call("sdkSelectBank", "BB", 2, bank)
    start = agent.peek(agent.address("sdkTicks"))[0]
    agent.idle(1.0)
    assert 62 <= (agent.peek(agent.address("sdkTicks"))[0] - start) & 0xFF <= 66
    assert agent.call("sdkSelectBank", "BB", 2, 0).ret_byte == bank
