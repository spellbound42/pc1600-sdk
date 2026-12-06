"""S3 directories, FBD only: subdirectories first with '/', ENTER or + into one, - up,
/ to the root."""

import pytest

from conftest import RAM_MODULE, format_s2, host_files, inverted, screen, start

pytestmark = pytest.mark.only("FBD")


def browser(make_machine, s3):
    """S3 with GAMES (PONG.BAS) and TOOLS.DIR (empty) beside the template files, S3 active."""
    (s3 / "GAMES").mkdir()
    (s3 / "GAMES" / "PONG.BAS").write_bytes(b'10 PRINT "PONG"\r\n\x1a')
    (s3 / "TOOLS.DIR").mkdir()
    return start(format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))).key("right")


def test_subdirectories_come_first_with_a_slash(make_machine, s3):
    machine = browser(make_machine, s3).key("mode")
    assert screen(machine)[:3] == [
        "S3:" + "3 Files".rjust(23),           # path, the files only; root "S3:/" on the MEP r3
        "GAMES   /" + "<DIR>".rjust(17),
        "TOOLS   /DIR" + "<DIR>".rjust(14),
    ]
    assert screen(machine.key("mode"))[0] == "S2:  0 Files|S3:  3 Files"


def test_enter_goes_into_a_subdirectory(make_machine, s3):
    machine = browser(make_machine, s3)
    machine.key("enter")
    assert screen(machine) == [
        "S2:  0 Files|S3:  1 File",
        "<no files>  |PONG    .BAS",
        "            |",
        " CPY DEL REN DEV ALL FLT",
    ]
    assert screen(machine.key("mode"))[0] == "S3:/GAMES".ljust(18) + " 1 File"
    machine.key("mode -")
    assert screen(machine)[1] == "<no files>  |GAMES   /"


def test_an_empty_subdirectory(make_machine, s3):
    machine = browser(make_machine, s3).key("down enter")
    assert screen(machine)[:2] == ["S2:  0 Files|S3:  0 Files", "<no files>  |<no files>"]


def test_copy_goes_into_the_current_directory(make_machine, s3):
    machine = browser(make_machine, s3).key("enter f1 f1")
    assert screen(machine)[:2] == ["S2:  1 File |S3:  1 File", "PONG    .BAS|PONG    .BAS"]
    machine.key("left f1 f1 f2")                    # S2 to S3 again: exists, NO
    machine.key("right - left f1 f1")              # into the root of S3
    assert "PONG.BAS" in host_files(machine, s3)


def test_subdirectories_cannot_be_marked_or_operated(make_machine, s3):
    machine = browser(make_machine, s3).key("space")
    assert not inverted(machine, 13, 1)
    for key in ("f1", "f2", "f3"):
        assert screen(machine.key(key))[2:] == ["            |TOOLS   /DIR", " CPY DEL REN DEV ALL FLT"]
    machine.key("f5")                               # ALL: the files only
    assert not inverted(machine, 13, 1) and not inverted(machine, 13, 2)
    machine.key("f2")
    assert screen(machine)[2] == "Delete 3 files?"


def test_a_long_path_is_cut_at_the_front(make_machine, s3):
    (s3 / "LEVEL1" / "LEVEL2" / "LEVEL3").mkdir(parents=True)
    machine = start(format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3)))
    machine.key("right enter enter enter mode")
    assert screen(machine)[0] == "S3:..EVEL2/LEVEL3" + "0 Files".rjust(9)


def test_a_vanished_subdirectory_gives_an_error(make_machine, s3):
    machine = browser(make_machine, s3)
    screen(machine)                                 # the driver runs the steps up to here
    (s3 / "TOOLS.DIR").rmdir()
    machine.key("down enter")
    assert screen(machine)[2:] == ["TOOLS.DIR: no directory", " OK"]
    assert screen(machine.key("f1"))[1:3] == ["<no files>  |GAMES   /", "            |DATA    .BIN"]


def test_the_directory_stays_current_after_the_end(make_machine, s3):
    machine = browser(make_machine, s3).key("enter break").wait(1)
    machine.type('FILES"S3:"').wait(2)
    assert any(line.startswith("PONG    .BAS") for line in screen(machine))


@pytest.mark.only("FB")
def test_fb_shows_no_subdirectories(make_machine, s3):
    (s3 / "GAMES").mkdir()
    machine = start(format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3)))
    assert screen(machine)[:2] == ["S2:  0 Files|S3:  3 Files", "<no files>  |DATA    .BIN"]


def test_plus_goes_into_a_subdirectory_and_minus_up(make_machine, s3):
    machine = browser(make_machine, s3).key("+")
    assert screen(machine)[1] == "<no files>  |PONG    .BAS"
    assert screen(machine.key("+"))[2:] == ["            |", " CPY DEL REN DEV ALL FLT"]   # a file
    machine.key("-")
    assert screen(machine)[1:3] == ["<no files>  |GAMES   /", "            |TOOLS   /DIR"]
    assert screen(machine.key("-"))[1] == "<no files>  |GAMES   /"      # root: nothing


def test_slash_goes_to_the_root(make_machine, s3):
    (s3 / "LEVEL1" / "LEVEL2").mkdir(parents=True)
    machine = start(format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3)))
    machine.key("right enter enter mode")
    assert screen(machine)[0] == "S3:/LEVEL1/LEVEL2" + "0 Files".rjust(9)
    assert screen(machine.key("/"))[0] == "S3:" + "3 Files".rjust(23)
    assert screen(machine.key("/"))[1] == "LEVEL1  /" + "<DIR>".rjust(17)   # root: nothing


def test_refresh_shows_the_root_if_the_directory_is_gone(make_machine, s3):
    machine = browser(make_machine, s3).key("down +")
    screen(machine)                                 # the driver runs the steps up to here
    (s3 / "TOOLS.DIR").rmdir()
    machine.key("*")
    assert screen(machine)[:3] == [
        "S2:  0 Files|S3:  3 Files",
        "<no files>  |GAMES   /",
        "            |DATA    .BIN",
    ]


@pytest.mark.only("FB")
def test_fb_ignores_the_directory_keys(make_machine, s3):
    machine = start(format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))).key("right")
    before = screen(machine)
    assert screen(machine.key("+ - /")) == before
