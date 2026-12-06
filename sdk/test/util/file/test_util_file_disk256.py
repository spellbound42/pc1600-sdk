"""util/file: sdkReadAvailableBytes on a RAM disk of 256 KB in S2, above 16 bit."""

import struct

from files import OK, format_ram_disk, get_alloc
from test_util_file_disk import available

MACHINE = {"slot_2": "$emu/ram-256k.module.yaml"}
prepare = format_ram_disk


def test_read_available_bytes_32_bit(agent):
    per_cluster, sector, free = get_alloc(agent)
    result, data = available(agent)
    assert result == OK
    assert per_cluster * sector * free > 0xFFFF
    assert struct.unpack("<L", data)[0] == per_cluster * sector * free
