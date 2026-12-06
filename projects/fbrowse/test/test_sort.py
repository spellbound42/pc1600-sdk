"""Sorted lists (FEATURE_SORT), FBD only: subdirectories, then files, each in name order. FB shows
the order of the device."""

import pytest

from conftest import RAM_MODULE, copy_to_s2, format_s2, screen, start


def s2_in_reverse_order(make_machine, s3):
    """S2 with ZULU.TXT before ALPHA.TXT in its directory: the RAM disk keeps the order of creation."""
    machine = format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))
    copy_to_s2(machine, "NOTE.TXT", "ZULU.TXT")
    return start(copy_to_s2(machine, "NOTE.TXT", "ALPHA.TXT"))


@pytest.mark.only("FBD")
def test_fbd_sorts_the_files(make_machine, s3):
    assert [line[:12] for line in screen(s2_in_reverse_order(make_machine, s3))[1:3]] == [
        "ALPHA   .TXT", "ZULU    .TXT"]


@pytest.mark.only("FB")
def test_fb_keeps_the_order_of_the_device(make_machine, s3):
    assert [line[:12] for line in screen(s2_in_reverse_order(make_machine, s3))[1:3]] == [
        "ZULU    .TXT", "ALPHA   .TXT"]


@pytest.mark.only("FBD")
def test_fbd_sorts_subdirectories_first(make_machine, s3):
    for name in ("ZDIR", "ADIR"):
        (s3 / name).mkdir()
    machine = start(make_machine(host_drive=s3)).key("right mode")
    assert [line[:9] for line in screen(machine)[1:3]] == ["ADIR    /", "ZDIR    /"]


@pytest.mark.only("FBD")
def test_fbd_zoom_shows_the_sizes_of_100_files(make_machine, s3):
    # paneSizes finds the sizes by binary search in the sorted list, the count has three digits
    for n in range(97):
        (s3 / f"F{n:03}.TXT").write_bytes(b"X" * (n + 1))
    machine = start(make_machine(host_drive=s3)).key("right mode")
    assert screen(machine)[0] == "S3:" + "100 Files".rjust(23)
    sizes = {f"F{n:03}    .TXT": n + 1 for n in range(97)} | {"NOTE    .TXT": 7}
    for keys in ("down " * 5, "down " * 50, "down " * 50):
        for line in screen(machine.key(keys))[1:3]:
            if line[:12] in sizes:
                assert int(line[12:]) == sizes[line[:12]], line
    assert screen(machine)[2][:12] == "NOTE    .TXT"     # the last file
