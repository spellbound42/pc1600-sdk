"""util/memory: S2 as extension memory of S0, a ROM module in S1."""

import pytest

MACHINE = {"slot_1": "$emu/rom-32k.module.yaml",   # ROM in S1
           "slot_2": "CE-1600M"}                   # 32 KB RAM in S2, BASIC takes it into S0

S0MTB, ADTBL, S2RAMSIZ = 0xF02A, 0xF1D5, 0xF05B


@pytest.mark.parametrize("page,bank", [(2, 3), (2, 6), (1, 0)])
def test_select_bank(agent, page, bank):
    agent.call("sdkSelectBank", "BB", page, bank)
    old, now = agent._ret()[:2]
    assert now == bank
    assert old == {1: 3, 2: 2}[page]                    # port &31 = &26 with the CE-1600M in S0


def test_writable_ram_s2(agent):
    agent.call("sdkIsWritableRAM", "B", 2)
    assert agent.ret_bool


def test_writable_ram_rom(agent):
    agent.call("sdkIsWritableRAM", "B", 1)
    assert not agent.ret_bool


@pytest.mark.parametrize("slot,expected", [(2, True), (1, False)])
def test_slot_in_s0(agent, slot, expected):
    assert agent.peek(S0MTB)[0] == 4
    agent.call("sdkIsSlotInS0", "B", slot)
    assert agent.ret_bool == expected


@pytest.mark.parametrize("slot,expected", [(1, True), (2, False)])
def test_slot_in_s0_s1_only(agent, slot, expected):
    agent.poke(ADTBL + 4, bytes([0x11, 0x01]))          # logical banks 4, 5 from S1
    agent.call("sdkIsSlotInS0", "B", slot)
    assert agent.ret_bool == expected


def test_slot_in_s0_s0mtb_unused(agent):
    agent.poke(S0MTB, bytes([0]))                       # unused
    agent.poke(ADTBL, bytes([0x02]))                    # TITLE slot 2, not a logical bank
    agent.call("sdkIsSlotInS0", "B", 2)
    assert not agent.ret_bool


def test_slot_in_s0_below_s0mtb(agent):
    agent.poke(ADTBL + 3, bytes([0x22, 0x11, 0x01]))    # S2 in logical bank 3, S0 from 4
    agent.call("sdkIsSlotInS0", "B", 2)
    assert not agent.ret_bool


@pytest.mark.parametrize("slot,kb", [(2, 32), (1, 0)])  # RAM in S2, ROM in S1
def test_slot_ram(agent, slot, kb):
    assert agent.peek(S2RAMSIZ)[0] == 16                # 2 KB units
    agent.call("sdkReadSlotRAMKB", "B", slot)
    assert agent.ret_word == kb
