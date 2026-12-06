"""Filter per pane with ? and * on F6 FLT, FBD only."""

import pytest

from conftest import RAM_MODULE, copy_to_s2, format_s2, screen, start

pytestmark = pytest.mark.only("FBD")


def browser(make_machine, s3):
    """S3 with GAMES beside the template files DATA.BIN, HELLO.BAS, NOTE.TXT, S3 active."""
    (s3 / "GAMES").mkdir()
    return start(format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))).key("right")


def test_flt_filters_and_shows_the_mask(make_machine, s3):
    machine = browser(make_machine, s3).key("f6")
    assert screen(machine)[2:] == ["Filter:", "                     ESC"]
    machine.type("*.BAS")
    assert screen(machine)[:3] == [
        "S2:  0 Files|S3:  1*File",
        "<no files>  |GAMES   /",                    # subdirectories are not filtered
        "            |HELLO   .BAS",
    ]
    assert screen(machine.key("mode"))[0] == "S3:" + "*.BAS".rjust(23)


def test_the_mask_can_be_edited_and_cleared(make_machine, s3):
    machine = browser(make_machine, s3).key("f6").type("*.BAS")
    machine.key("f6")
    assert screen(machine)[2] == "Filter: *.BAS"
    machine.key("bs bs bs").type("TXT")
    assert screen(machine)[2] == "            |NOTE    .TXT"
    machine.key("f6 cl enter")
    assert screen(machine)[0] == "S2:  0 Files|S3:  3 Files"


def test_esc_keeps_the_filter(make_machine, s3):
    machine = browser(make_machine, s3).key("f6").type("D*")
    machine.key("f6 cl")
    machine.key("f6")                               # ESC in the input
    assert screen(machine)[:3] == ["S2:  0 Files|S3:  1*File", "<no files>  |GAMES   /",
                                   "            |DATA    .BIN"]


@pytest.mark.parametrize("mask, names", [
    ("H*", ["HELLO   .BAS"]),                       # without a dot any extension
    ("?OTE", ["NOTE    .TXT"]),
    ("*.B??", ["DATA    .BIN", "HELLO   .BAS"]),
    ("X*", []),
])
def test_masks(make_machine, s3, mask, names):
    machine = start(format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))).key("right f6")
    machine.type(mask).key("mode")
    lines = screen(machine)
    assert lines[0] == "S3:" + mask.rjust(23)
    assert [line[:12] for line in lines[1:1 + len(names)]] == names
    if not names:
        assert lines[1] == "<no files>"


def test_an_invalid_mask_is_refused(make_machine, s3):
    machine = browser(make_machine, s3).key("f6").type("A.B.C")
    assert screen(machine)[2:] == ["A.B.C: invalid name", " OK"]
    assert screen(machine.key("f1"))[0] == "S2:  0 Files|S3:  3 Files"


def test_the_filter_stays_on_a_change_of_directory(make_machine, s3):
    machine = browser(make_machine, s3)
    (s3 / "GAMES" / "PONG.BAS").write_bytes(b'10 PRINT "PONG"\r\n\x1a')
    (s3 / "GAMES" / "PONG.TXT").write_bytes(b"PONG\r\n")
    machine.key("f6").type("*.TXT")
    machine.key("+")
    assert screen(machine)[:2] == ["S2:  0 Files|S3:  1*File", "<no files>  |PONG    .TXT"]


def test_dev_clears_the_filter(make_machine, s3):
    machine = start(copy_to_s2(format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3)),
                               "HELLO.BAS", "HELLO.BAS"))
    machine.key("f6").type("*.TXT")
    assert screen(machine)[:2] == ["S2:  0*Files|S3:  3 Files", "<no files>  |DATA    .BIN"]
    machine.key("f4 f4")                            # none, then S2 again (S3 is in the other pane)
    assert screen(machine)[:2] == ["S2:  1 File |S3:  3 Files", "HELLO   .BAS|DATA    .BIN"]


def test_all_marks_the_filtered_files_only(make_machine, s3):
    machine = browser(make_machine, s3).key("f6").type("*.B*")
    assert screen(machine.key("f5 f2"))[2] == "Delete 2 files?"
