"""rom/ramdisk: WPCHK, SET_ID, INITMDSK on a RAM disk in S2."""

import pytest

from files import format_ram_disk, get_alloc, search, write_file

MACHINE = {"slot_2": "CE-1600M"}
prepare = format_ram_disk

CPU = "SC7852"
HEADER, ROW = 0x8000, 0x8008                # module start in bank 2, format row of SET_ID
ROW_SIZE = 0x13


def header(agent, count=0x20):
    return agent.machine.peek(CPU, "memory", HEADER, count, bank=2)


def poke_header(agent, offset, value):
    agent.machine.poke(CPU, "memory", HEADER + offset, bytes([value]), bank=2)


def test_formatted_disk_has_a_header(agent):
    data = header(agent)
    assert data[0] == 0x55 and data[7] == 0x81 and sum(data) % 256 == 0


def test_wpchk_writable(agent):
    agent.call("WPCHK", "B", 2)
    assert agent.ret_bool is False


def test_wpchk_protected(agent):
    data = header(agent)
    poke_header(agent, 7, 0x01)                                 # write protected
    poke_header(agent, 2, (data[2] + 0x80) & 0xFF)              # checksum stays right
    assert sum(header(agent)) % 256 == 0
    agent.call("WPCHK", "B", 2)
    assert agent.ret_bool is True


def test_wpchk_empty_slot(agent):
    agent.call("WPCHK", "B", 1)
    assert agent.ret_bool is False


def test_set_id_clears_the_disk(agent):
    free = get_alloc(agent)
    row = agent.machine.peek(CPU, "memory", ROW, ROW_SIZE, bank=2)
    write_file(agent, "DATA.BIN", records=3)
    assert get_alloc(agent) != free
    agent.set_buf(row)
    agent.call("SET_ID", "B", 2)
    assert search(agent)[0] == []
    assert get_alloc(agent) == free


def test_initmdsk(agent):
    write_file(agent, "DATA.BIN")
    agent.call("INITMDSK", "BB", 2, 0)
    assert agent.ret_bool is True
    assert search(agent)[0] == []
