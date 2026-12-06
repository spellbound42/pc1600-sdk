"""rom/file: the file IOCS on a RAM disk in S2."""

import struct

import pytest

from files import (DIRENT_ATTR, ERR_NO_DATA, ERR_NO_DEVICE, ERR_NO_MEDIA, ERR_NOT_FOUND, MODE_IN,
                   MODE_OUT, OK, dma, file_call, format_ram_disk, get_alloc, record, search, set_dma,
                   set_fcb, write_file)

MACHINE = {"slot_2": "CE-1600M"}
prepare = format_ram_disk


# ── tests ──────────────────────────────────────────────────────────────

def test_write_and_read_back(agent):
    write_file(agent, "DATA.BIN", records=2)
    set_fcb(agent, "DATA.BIN", MODE_IN)
    assert file_call(agent, "OPEN_FILE") == OK
    for n in range(2):
        set_dma(agent)
        assert file_call(agent, "SEQUENTIAL_RD") == OK
        assert dma(agent) == record(n)
    assert file_call(agent, "SEQUENTIAL_RD") == ERR_NO_DATA
    assert file_call(agent, "CLOSE_FILE") == OK


def test_open_missing_file(agent):
    set_fcb(agent, "MISSING.BIN")
    assert file_call(agent, "OPEN_FILE") == ERR_NOT_FOUND


@pytest.mark.parametrize("device,error", [("S1", ERR_NO_MEDIA), ("QQ", ERR_NO_DEVICE)])
def test_open_bad_device(agent, device, error):
    set_fcb(agent, "DATA.BIN", device=device)
    assert file_call(agent, "OPEN_FILE") & error


def test_search(agent):
    assert search(agent) == ([], ERR_NOT_FOUND)
    write_file(agent, "ONE.BIN")
    write_file(agent, "TWO.BIN")
    write_file(agent, "TWO.TXT")
    assert search(agent) == (["ONE     BIN", "TWO     BIN", "TWO     TXT"], ERR_NOT_FOUND)
    assert search(agent, "TWO.???") == (["TWO     BIN", "TWO     TXT"], ERR_NOT_FOUND)
    assert search(agent, "???.BIN") == (["ONE     BIN", "TWO     BIN"], ERR_NOT_FOUND)


def test_delete(agent):
    write_file(agent, "ONE.BIN")
    write_file(agent, "TWO.BIN")
    set_fcb(agent, "ONE.BIN")
    assert file_call(agent, "DELETE_FILE") == OK
    assert search(agent)[0] == ["TWO     BIN"]
    set_fcb(agent, "ONE.BIN")
    assert file_call(agent, "DELETE_FILE") == ERR_NOT_FOUND


def test_create_replaces_a_file(agent):
    write_file(agent, "DATA.BIN", records=2)
    write_file(agent, "DATA.BIN", records=1)
    assert search(agent)[0] == ["DATA    BIN"]
    set_fcb(agent, "DATA.BIN")
    agent.call("GET_LENGTH")
    assert struct.unpack("<I", agent.buf(4))[0] == 1


def test_rename(agent):
    write_file(agent, "OLD.BIN")
    set_fcb(agent, "OLD.BIN", newname="NEW.BIN")
    assert file_call(agent, "RENAME_FILE") == OK
    assert search(agent)[0] == ["NEW     BIN"]


def test_rename_to_existing_name(agent):
    write_file(agent, "ONE.BIN")
    write_file(agent, "TWO.BIN")
    set_fcb(agent, "ONE.BIN", newname="TWO.BIN")
    assert file_call(agent, "RENAME_FILE") != OK
    assert search(agent)[0] == ["ONE     BIN", "TWO     BIN"]


def test_get_alloc(agent):
    per_cluster, sector, free = get_alloc(agent)
    assert sector == 512 and per_cluster >= 1
    write_file(agent, "DATA.BIN")
    assert get_alloc(agent) == (per_cluster, sector, free - 1)


@pytest.mark.parametrize("records", [1, 3])
def test_get_length(agent, records):
    write_file(agent, "DATA.BIN", records=records)
    set_fcb(agent, "DATA.BIN")
    agent.set_buf(b"\xEE" * 4)
    assert file_call(agent, "GET_LENGTH") == OK
    assert struct.unpack("<I", agent.buf(4))[0] == records


def test_set_attrb(agent):
    write_file(agent, "DATA.BIN")
    set_fcb(agent, "DATA.BIN", attr=0x01)
    assert file_call(agent, "SET_ATTRB") == OK
    set_dma(agent)
    set_fcb(agent, "DATA.BIN")
    assert file_call(agent, "SEARCH_FIRST") == OK
    assert dma(agent, 32)[DIRENT_ATTR] == 0x01
