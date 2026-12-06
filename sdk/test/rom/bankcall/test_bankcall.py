"""rom/bankcall: BANKCALL, BANKJUMP, JPHLA."""

import pytest

from sdkcall import CPU

MACHINE = {"slot_2": "CE-1600M"}        # 32 KB RAM in S2, banks 2 and 3 of page 2

TARGET = 0x8000                         # target code in bank 2 and bank 3, page 2
# With the CE-1600M BASIC runs with bank 2 in page 2 (port &31 = &26), so bank 3 is the one that
# switches. &F07D is &04 already, the value during the call is checked anyway.
ROM3A = 0x04                            # &F07D during a bank call (PC-1600_bankcall.asm, ROM3A)


def field(map_value, page):
    return [map_value & 0x01, (map_value >> 1) & 0x07, (map_value >> 4) & 0x07, map_value >> 7][page]


def poke_target(agent, bank):
    """IN A,(&31) / LD (rec),A / LD A,(&F07D) / LD (rec+1),A / LD HL,rec+2 / INC (HL) /
    LD A,bank / LD (rec+3),A / RET"""
    rec = agent.address("rec")
    lo, hi = rec & 0xFF, rec >> 8
    code = [0xDB, 0x31, 0x32, lo, hi, 0x3A, 0x7D, 0xF0, 0x32, lo + 1, hi,
            0x21, lo + 2, hi, 0x34, 0x3E, bank, 0x32, lo + 3, hi, 0xC9]
    agent.machine.poke(CPU, "memory", TARGET, bytes(code), bank=bank)


@pytest.fixture
def targets(agent):
    poke_target(agent, 2)
    poke_target(agent, 3)
    return agent


def rec(agent):
    return agent.peek(agent.address("rec"), 4)


@pytest.mark.parametrize("bank", [2, 3])
def test_bankcall(targets, bank):
    agent = targets
    agent.call("BANKCALL", "BH", bank, TARGET)
    before, cd_before, after, cd_after = agent._ret()[:4]
    during, cd_during, count, marker = rec(agent)
    assert (count, marker) == (1, bank)                 # the copy in that bank ran once
    assert field(during, 2) == bank
    for page in (0, 1, 3):                              # only the page of the target changes
        assert field(during, page) == field(before, page)
    assert cd_during == ROM3A
    assert (after, cd_after) == (before, cd_before)     # restored by RETFILE


def test_bankcall_page3(agent):
    agent.call("BANKCALL", "BH", 0, agent.address("target3"))
    before, _, after, _ = agent._ret()[:4]
    during, cd_during, count, marker = rec(agent)
    assert (count, marker) == (1, 0xC3)
    assert during == before == after
    assert cd_during == ROM3A


def test_bankcall_twice(targets):
    agent = targets
    agent.call("BANKCALL", "BH", 2, TARGET).call("BANKCALL", "BH", 3, TARGET)
    assert rec(agent)[2:] == bytes([2, 3])


@pytest.mark.parametrize("bank", [2, 3])
def test_bankjump(targets, bank):
    agent = targets
    agent.call("BANKJUMP", "BH", bank, TARGET)
    before, cd_before, after, cd_after = agent._ret()[:4]
    mask_before, mask_after = agent.buf(2)
    during, cd_during, count, marker = rec(agent)
    assert (count, marker) == (1, bank)
    assert field(during, 2) == bank
    for page in (0, 1, 3):
        assert field(during, page) == field(before, page)
    assert cd_during == ROM3A
    assert after == during                              # not restored
    assert cd_after == ROM3A
    assert mask_after == mask_before                    # port &35 cleared only during the switch


@pytest.mark.parametrize("bank", [2, 3])
def test_jphla_returns(targets, bank):
    """[RESOLVED] SH: a jump. ROM: 001B is RST 18 to 087E, so the target returns through BANKJP,
    which restores port &31 and &F07D (#0,&0AE4)."""
    agent = targets
    agent.call("JPHLA", "BH", bank, TARGET)
    before, cd_before, after, cd_after = agent._ret()[:4]
    during, cd_during, count, marker = rec(agent)
    assert (count, marker) == (1, bank)
    assert field(during, 2) == bank
    assert field(during, 0) == field(during, 1) == 0    # BANKJP sets pages 0 and 1 to bank 0
    assert field(during, 3) == field(before, 3)
    assert cd_during == ROM3A
    assert (after, cd_after) == (before, cd_before)


def test_jphla_flags_dropped(targets):
    """b7 and b6 of A are flags of USERINT, JPHLA2 drops them (#0,&087E)."""
    agent = targets
    agent.call("JPHLA", "BH", 0xC0 | 2, TARGET)
    during, _, count, marker = rec(agent)
    assert (count, marker) == (1, 2)
    assert field(during, 2) == 2
