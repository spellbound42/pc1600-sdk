"""Helpers for stubs with the file thunks of rom/file: an FCB in fcb, a record in dma."""

import struct

FCB_TOTAL_SIZE, RECORD = 313, 256
FLMD, FNAM, FATT, FCB_NEWNAME = 0x05, 0x09, 0x14, 0x29
DIRENT_ATTR = 0x0B
MODE_IN, MODE_OUT = 0x01, 0x02
OK = 0x00
ERR_NO_DEVICE, ERR_NO_MEDIA, ERR_NO_DATA, ERR_NOT_FOUND = 0x80, 0x20, 0x04, 0x01


def name83(name):
    base, _, ext = name.partition(".")
    return base.ljust(8).encode() + ext.ljust(3).encode()


def set_fcb(agent, name, mode=MODE_IN, device="S2", newname=None, attr=0):
    fcb = bytearray(FCB_TOTAL_SIZE)
    fcb[1:5] = device.encode().ljust(4, b"\0")
    fcb[FLMD] = mode
    fcb[FNAM:FNAM + 11] = name83(name)
    fcb[FATT] = attr
    if newname:
        fcb[FCB_NEWNAME:FCB_NEWNAME + 11] = name83(newname)
    agent.poke(agent.address("fcb"), bytes(fcb))


def set_dma(agent, data=bytes(RECORD)):
    agent.poke(agent.address("dma"), data)
    agent.call("SET_DMA")
    assert agent.ret_byte == OK


def dma(agent, count=RECORD):
    return agent.peek(agent.address("dma"), count)


def file_call(agent, name):
    agent.call(name)
    return agent.ret_byte


def record(n):
    return bytes((n + i) & 0xFF for i in range(RECORD))


def write_file(agent, name, records=1):
    set_fcb(agent, name, MODE_OUT)
    assert file_call(agent, "CREATE_FILE") == OK
    for n in range(records):
        set_dma(agent, record(n))
        assert file_call(agent, "SEQUENTIAL_WR") == OK
    assert file_call(agent, "CLOSE_FILE") == OK


def search(agent, pattern="????????.???"):
    """Names found by SEARCH FIRST / NEXT and the result that ended the search."""
    set_dma(agent)
    set_fcb(agent, pattern)
    found, result = [], file_call(agent, "SEARCH_FIRST")
    while result == OK:
        found.append(dma(agent, 11).decode())
        result = file_call(agent, "SEARCH_NEXT")
    return found, result


def get_alloc(agent):
    """(sectors per cluster, sector size, free clusters) of S2."""
    set_fcb(agent, "")
    assert file_call(agent, "GET_ALLOC") == OK
    return struct.unpack("<BHH", agent.buf(5))


def format_ram_disk(machine):
    """prepare() of a test file: a RAM disk on the whole module in S2."""
    machine.type('INIT"S2:","F"').wait(3).key("cl")
