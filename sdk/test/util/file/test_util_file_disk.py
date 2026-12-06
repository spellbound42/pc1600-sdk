"""util/file: sdkReadAvailableBytes on a RAM disk in S2."""

import struct

import pytest

from files import ERR_NO_DEVICE, ERR_NO_MEDIA, OK, format_ram_disk, get_alloc, set_fcb, write_file

MACHINE = {"slot_2": "CE-1600M"}
prepare = format_ram_disk

BYTES = 192                             # buf offset of the result, see stub.c
FILL = b"\xEE" * 4


def available(agent, device="S2"):
    """sdkReadAvailableBytes: result, bytes"""
    set_fcb(agent, "", device=device)
    agent.set_buf(FILL, BYTES)
    agent.call("sdkReadAvailableBytes")
    return agent.ret_byte, agent.buf(4, BYTES)


def test_read_available_bytes(agent):
    per_cluster, sector, free = get_alloc(agent)
    result, data = available(agent)
    assert result == OK
    assert struct.unpack("<L", data)[0] == per_cluster * sector * free


def test_read_available_bytes_after_write(agent):
    per_cluster, sector, _ = get_alloc(agent)
    before = struct.unpack("<L", available(agent)[1])[0]
    write_file(agent, "DATA.BIN")
    result, data = available(agent)
    assert result == OK
    assert struct.unpack("<L", data)[0] == before - per_cluster * sector


@pytest.mark.parametrize("device,error", [("S1", ERR_NO_MEDIA), ("QQ", ERR_NO_DEVICE)])
def test_read_available_bytes_error(agent, device, error):
    """the ROM error comes back, the bytes stay unchanged"""
    result, data = available(agent, device)
    assert result & error
    assert data == FILL
