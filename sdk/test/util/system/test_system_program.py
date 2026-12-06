"""util/system: called from line 10 of a BASIC program."""

PROGRAM = True
CURLINE = 0xF89C


def test_not_direct_mode(agent):
    assert agent.peek(CURLINE, 2) == bytes([0x00, 0x0A])                 # line 10, high byte first
    agent.call("sdkIsDirectMode")
    assert not agent.ret_bool
