"""Zoom level 1: MODE switches between the split view and the active pane over the full width."""

import pytest

from conftest import RAM_MODULE, copy_to_s2, cursor_at, format_s2, menu_line, screen, start


def browser(make_machine, s3):
    machine = format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))
    copy_to_s2(machine, "NOTE.TXT", "A.TXT")
    copy_to_s2(machine, "DATA.BIN", "B.BIN")
    return start(machine)


def test_mode_shows_protect_size_and_free_space(make_machine, s3):
    machine = format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))
    copy_to_s2(machine, "NOTE.TXT", "A.TXT")
    copy_to_s2(machine, "DATA.BIN", "B.BIN")
    machine.type('SET"S2:B.BIN","P"').wait(1)
    lines = screen(start(machine).key("mode"))
    assert lines[0] == "S2:  2 Files" + "244".rjust(8) + "K free"     # 249,856 bytes
    assert lines[1] == "A       .TXT" + "7".rjust(14)
    assert lines[2] == "B       .BIN P" + "20".rjust(12)
    assert lines[3] == menu_line(machine)
    assert cursor_at(machine, 0, 1)


def test_large_sizes_are_grouped(make_machine, s3):
    (s3 / "BIG.TXT").write_bytes(b"X" * 1234567)
    machine = browser(make_machine, s3).key("right mode")
    assert screen(machine)[1] == "BIG     .TXT" + "1,234,567".rjust(14)


def test_mode_returns_to_the_split_view(make_machine, s3):
    machine = browser(make_machine, s3).key("mode mode")
    assert screen(machine) == [
        "S2:  2 Files|S3:  3 Files",
        "A       .TXT|DATA    .BIN",
        "B       .BIN|HELLO   .BAS",
        menu_line(machine),
    ]


def test_cursor_and_marks_stay_when_zooming(make_machine, s3):
    machine = browser(make_machine, s3).key("space mode")
    assert cursor_at(machine, 0, 2)
    machine.key("mode")
    assert cursor_at(machine, 0, 2)


def test_sizes_are_right_after_a_copy_from_zoom(make_machine, s3):
    # the copy takes the buffer of the sizes, the source pane is not read again
    machine = start(format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))).key("right mode")
    machine.key("f1 f1")
    assert screen(machine)[1] == "DATA    .BIN" + "20".rjust(14)


@pytest.mark.only("FB")
def test_f6_does_nothing_in_fb(make_machine, s3):
    # FB has no directories, FBD: test_dirs.py
    machine = browser(make_machine, s3)
    split = screen(machine)
    assert screen(machine.key("f6")) == split
    zoomed = screen(machine.key("mode"))
    assert screen(machine.key("f6")) == zoomed
