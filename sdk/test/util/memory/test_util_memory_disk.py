"""util/memory: S2 as RAM disk, S1 empty."""

import pytest
from files import format_ram_disk

MACHINE = {"slot_2": "CE-1600M"}
prepare = format_ram_disk

CPU = "SC7852"
HEADER = 0x8000                         # module header in bank 2


def test_writable_ram_disk(agent):
    agent.call("sdkIsWritableRAM", "B", 2)
    assert agent.ret_bool


def test_writable_ram_protected(agent):
    data = agent.machine.peek(CPU, "memory", HEADER, 8, bank=2)
    for offset, value in ((7, 0x01), (2, (data[2] + 0x80) & 0xFF)):       # write protected, sum kept
        agent.machine.poke(CPU, "memory", HEADER + offset, bytes([value]), bank=2)
    agent.call("sdkIsWritableRAM", "B", 2)
    assert not agent.ret_bool


def test_writable_ram_empty_slot(agent):
    agent.call("sdkIsWritableRAM", "B", 1)
    assert not agent.ret_bool


@pytest.mark.parametrize("slot", [1, 2])
def test_slot_not_in_s0(agent, slot):
    agent.call("sdkIsSlotInS0", "B", slot)
    assert not agent.ret_bool


@pytest.mark.parametrize("slot", [1, 2])                # file header in S2, S1 empty
def test_slot_ram_none(agent, slot):
    agent.call("sdkReadSlotRAMKB", "B", slot)
    assert agent.ret_word == 0
