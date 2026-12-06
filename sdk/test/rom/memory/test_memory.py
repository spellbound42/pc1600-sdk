"""rom/memory: BANKREAD, BANKSET, MEMORYCHK, SSLOTMP, SETPRSLOT, SLOT1MAP, SLOT2MAP, EXROMWK."""

import struct

import pytest

from sdkcall import CPU

MACHINE = {"slot_1": "$emu/rom-32k.module.yaml",   # 32 KB ROM in S1, banks 0 and 1 of page 2
           "slot_2": "CE-1600M"}                   # 32 KB RAM in S2, banks 2 and 3 of page 2

PORT_MAP, PORT_SLT = 0x31, 0x3C
SLT_MIRROR = 0xF08D
ADTBL = (0xF015, 22)                    # &F015-&F02A, rebuilt by SSLOTMP (PC-1600_memmap.asm)
PRSLOT = (0xF050, 12)                   # &F050-&F05B, rebuilt by SETPRSLOT


def port(agent, number, space="io-written"):
    return agent.machine.peek(CPU, space, number)[0]


def word(agent, address):
    return struct.unpack("<H", agent.peek(address, 2))[0]


def bank_of(map_value, page):
    return [map_value & 0x01, (map_value >> 1) & 0x07, (map_value >> 4) & 0x07, map_value >> 7][page]


@pytest.mark.parametrize("page", [0, 1, 2, 3])
def test_bankread(agent, page):
    agent.call("BANKREAD", "B", page)
    assert agent.ret_byte == bank_of(port(agent, PORT_MAP), page)


@pytest.mark.parametrize("page,bank", [(1, 0), (1, 3), (2, 2), (2, 6)])
def test_bankset(agent, page, bank):
    agent.call("BANKSET", "BB", page, bank)
    ok, read_back, map_value = agent._ret()[:3]
    assert ok == 1
    assert read_back == bank
    assert bank_of(map_value, page) == bank


@pytest.mark.parametrize("bank,high,result", [
    (2, 0x80, 0x01),        # CE-1600M in S2: RAM
    (3, 0xB8, 0x01),        # its last half
    (0, 0x80, 0x03),        # rom-32k in S1: ROM, &55 at the block start
    (1, 0xB8, 0x00),        # its last half: same bytes as the first half, taken for a mirror (#0,09A5)
    (6, 0x80, 0x00),        # internal ROM: ROM only with &55 at the block start (#0,0A1E)
    (7, 0x80, 0x00),        # bank 7 unused
])
def test_memorychk(agent, bank, high, result):
    agent.call("MEMORYCHK", "BB", bank, high)
    assert agent.ret_byte == result


@pytest.mark.parametrize("name,area", [("SSLOTMP", ADTBL), ("SETPRSLOT", PRSLOT)])
def test_rebuilds_system_addresses(agent, name, area):
    address, count = area
    before = agent.peek(address, count)
    agent.poke(address, bytes(count))
    agent.call(name)
    assert agent.peek(address, count) == before


@pytest.mark.parametrize("mapping,bit", [(0, None), (1, 0x04)])
def test_slot1map(agent, mapping, bit):
    agent.call("SLOT1MAP", "B", mapping)
    value = port(agent, PORT_SLT)
    assert value & 0x04 == (bit or 0)
    assert agent.peek(SLT_MIRROR)[0] == value


@pytest.mark.parametrize("mapping,bits", [(0, 0x00), (1, 0x20), (2, 0x10)])
def test_slot2map(agent, mapping, bits):
    agent.call("SLOT2MAP", "B", mapping)
    value = port(agent, PORT_SLT)
    assert value & 0x30 == bits
    assert agent.peek(SLT_MIRROR)[0] == value


@pytest.mark.parametrize("module,size", [(0x0F, 256), (0x0F, 1024), (0x10, 2 * 313)])
def test_exromwk(agent, module, size):
    agent.call("EXROMWK", "BH", module, size)
    start = word(agent, 0xF02E + 2 * module)
    end = word(agent, 0xF02E + 2 * module - 2)
    assert end - start == size

