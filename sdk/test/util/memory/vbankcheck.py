"""Checks of sdkDetectVBanks, shared by the test files of the cards."""

CPU = "SC7852"
CELL = 0x8000                           # first byte of a vBank, probed by sdkDetectVBanks
S2_BANK_FIRST = 2


def cells(agent, vbanks, address=CELL):
    return bytes(agent.machine.peek(CPU, "memory", address, 1, bank=2, vbank=v)[0] for v in range(vbanks))


def poke_cell(agent, vbank, value):
    agent.machine.poke(CPU, "memory", CELL, bytes([value]), bank=2, vbank=vbank)


def detect(agent, bank=0, interrupts_off=False):
    """sdkDetectVBanks with bank in page 2 (0 = as BASIC left it), interrupts off before if asked:
    result, page 2 bank afterwards, interrupts on afterwards"""
    agent.call("sdkDetectVBanks", "BB", bank, int(interrupts_off))
    return tuple(agent._ret()[:3])


def check_all(agent, vbanks):
    """capacity, state kept, module content unchanged"""
    before = fill(agent, vbanks)
    port_before = cells(agent, vbanks, CELL + 1)
    assert detect(agent) == (vbanks, S2_BANK_FIRST, 1)
    assert cells(agent, vbanks) == before
    assert cells(agent, vbanks, CELL + 1) == port_before
    for bank in (S2_BANK_FIRST + 1, 6):                 # other bank in page 2 before the call
        assert detect(agent, bank) == (vbanks, bank, 1)
        assert cells(agent, vbanks) == before


def fill(agent, vbanks):
    """distinct first bytes; vBank 1 holds ~ref, so its probe writes ref there"""
    ref = cells(agent, 1)[0]
    values = ([ref, ref ^ 0xFF] + [(0x11 * v) & 0xFF for v in range(2, vbanks)])[:vbanks]
    for v, value in enumerate(values):
        poke_cell(agent, v, value)
    return bytes(values)
