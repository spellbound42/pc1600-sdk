"""Cursor, scrolling, pane switch and the end with BREAK."""

from conftest import RAM_MODULE, copy_to_s2, cursor_at, format_s2, menu_line, screen, start


def browser(make_machine, s3, files=5):
    machine = format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))
    for n in range(files):
        copy_to_s2(machine, "NOTE.TXT", f"FILE{n}.TXT")
    return start(machine)


def test_cursor_starts_on_first_file_left(make_machine, s3):
    machine = browser(make_machine, s3, files=1)
    assert cursor_at(machine, 0, 1)
    assert not cursor_at(machine, 13, 1)


def test_the_header_line_stays_while_scrolling(make_machine, s3):
    machine = browser(make_machine, s3).key("down down down down")
    assert screen(machine)[:3] == [
        "S2:  5 Files|S3:  3 Files",
        "FILE3   .TXT|DATA    .BIN",
        "FILE4   .TXT|HELLO   .BAS",
    ]
    assert cursor_at(machine, 0, 2)


# The driver names the UP/DN key next to RCL "rsv" (SH: D_Pf); KEYGET gives &09 for it.

def test_updn_hides_and_shows_the_header_line(make_machine, s3):
    machine = browser(make_machine, s3).key("rsv")
    assert screen(machine)[:3] == [
        "FILE0   .TXT|DATA    .BIN",
        "FILE1   .TXT|HELLO   .BAS",
        "FILE2   .TXT|NOTE    .TXT",
    ]
    assert cursor_at(machine, 0, 0)
    machine.key("rsv")
    assert screen(machine)[:2] == ["S2:  5 Files|S3:  3 Files", "FILE0   .TXT|DATA    .BIN"]
    assert cursor_at(machine, 0, 1)


def test_updn_scrolls_to_keep_the_cursor_shown(make_machine, s3):
    machine = browser(make_machine, s3).key("rsv down down")
    assert cursor_at(machine, 0, 2)
    machine.key("rsv")
    assert screen(machine)[:3] == ["S2:  5 Files|S3:  3 Files", "FILE1   .TXT|DATA    .BIN",
                                   "FILE2   .TXT|HELLO   .BAS"]
    assert cursor_at(machine, 0, 2)


def test_updn_in_zoom_level_1(make_machine, s3):
    machine = browser(make_machine, s3).key("mode rsv")
    assert screen(machine)[0].startswith("FILE0   .TXT")
    assert screen(machine.key("rsv"))[0].startswith("S2:  5 Files")


def test_rcl_hides_and_shows_the_menu_line(make_machine, s3):
    machine = browser(make_machine, s3).key("rcl")
    assert screen(machine)[3] == "FILE2   .TXT|NOTE    .TXT"
    assert screen(machine.key("rcl"))[3] == menu_line(machine)


def test_both_lines_hidden_give_four_list_lines(make_machine, s3):
    machine = browser(make_machine, s3).key("rsv rcl")
    assert screen(machine) == [
        "FILE0   .TXT|DATA    .BIN",
        "FILE1   .TXT|HELLO   .BAS",
        "FILE2   .TXT|NOTE    .TXT",
        "FILE3   .TXT|",
    ]
    machine.key("down down down down")
    assert cursor_at(machine, 0, 3)
    machine.key("rcl")                      # 3 lines again: the list scrolls by one
    assert screen(machine)[:3] == ["FILE2   .TXT|DATA    .BIN", "FILE3   .TXT|HELLO   .BAS",
                                   "FILE4   .TXT|NOTE    .TXT"]


def test_a_dialog_shows_the_hidden_menu_line(make_machine, s3):
    machine = browser(make_machine, s3).key("rcl f2")
    assert screen(machine)[2:] == ["Delete FILE0.TXT?", " YES                 ESC"]
    machine.key("f6")
    assert screen(machine)[3] == "FILE2   .TXT|NOTE    .TXT"


def test_cursor_stops_at_the_last_file(make_machine, s3):
    machine = browser(make_machine, s3).key("down " * 8)
    assert screen(machine)[2].startswith("FILE4   .TXT")
    assert cursor_at(machine, 0, 2)


def test_right_moves_the_cursor_to_the_other_pane(make_machine, s3):
    machine = browser(make_machine, s3, files=1).key("right")
    assert cursor_at(machine, 13, 1)
    assert not cursor_at(machine, 0, 1)


def test_truncated_list_ends_with_a_hint(make_machine, s3, variant):
    for n in range(variant.max_entries + 1 - 3):
        (s3 / f"F{n:03}.TXT").write_bytes(b"X\r\n\x1a")
    machine = browser(make_machine, s3, files=0).key("right").key("down " * (variant.max_entries + 2))
    assert screen(machine)[2] == "            |<truncated>"
    assert cursor_at(machine, 13, 1)


def test_dev_cycles_and_skips_missing_devices_and_the_other_pane(make_machine, s3):
    machine = browser(make_machine, s3, files=1).key("right")
    assert screen(machine.key("f4"))[:2] == ["S2:  1 File |<no device>", "FILE0   .TXT|<F4: DEV>"]
    assert screen(machine.key("f4"))[0] == "S2:  1 File |S3:  3 Files"      # S2 is on the left


def test_dev_includes_x(make_machine, s3, floppy):
    machine = format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3, printer="CE-1600P"))
    machine = start(machine.floppy(floppy)).key("right f4")
    assert screen(machine)[0] == "S2:  0 Files|X:   0 Files"


def test_break_returns_to_basic(make_machine, s3):
    machine = browser(make_machine, s3, files=1).key("break").wait(1)
    machine.type('PRINT "=";6*7').wait(1)
    assert "= 42" in screen(machine)
