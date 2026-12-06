"""Load: ENTER on a .BAS or .BIN file shows the command as the question, on YES FB ends and
BASIC runs it."""

import pytest

from conftest import RAM_MODULE, format_s2, screen, start


def browser(make_machine, s3):
    return start(format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))).key("right")


def listing(machine):
    return screen(machine.key("mode").type("LIST").wait(1))


def test_enter_loads_a_basic_program(make_machine, s3):
    machine = browser(make_machine, s3).key("down enter")
    assert screen(machine)[2:] == ['LOAD"S3:HELLO.BAS"?', " YES                 ESC"]
    machine.key("f1").wait(2)
    assert screen(machine)[:3] == ["", 'LOAD"S3:HELLO.BAS"', ">"]
    assert listing(machine)[0] == '10:PRINT "HELLO"'


def test_bin_loads_with_bload(make_machine, s3):
    machine = browser(make_machine, s3).key("enter f1").wait(2)
    assert screen(machine)[:3] == ["", 'BLOAD"S3:DATA.BIN"', ">"]


def test_other_extensions_are_not_loaded(make_machine, s3):
    machine = browser(make_machine, s3).key("down down")    # NOTE.TXT
    shown = screen(machine)
    assert screen(machine.key("enter")) == shown


def test_esc_stays_in_the_browser(make_machine, s3):
    machine = browser(make_machine, s3)
    shown = screen(machine)
    assert screen(machine.key("enter f6")) == shown


@pytest.mark.only("FBD")
def test_load_from_a_subdirectory(make_machine, s3):
    (s3 / "GAMES").mkdir()
    (s3 / "GAMES" / "PONG.BAS").write_bytes(b'10 PRINT "PONG"\r\n\x1a')
    machine = browser(make_machine, s3).key("enter enter f1").wait(2)
    assert screen(machine)[1] == 'LOAD"S3:PONG.BAS"'
    assert listing(machine)[0] == '10:PRINT "PONG"'


def test_load_from_s2(make_machine, s3):
    machine = browser(make_machine, s3).key("down f1 f1 left enter f1").wait(2)
    assert screen(machine)[1] == 'LOAD"S2:HELLO.BAS"'
    assert listing(machine)[0] == '10:PRINT "HELLO"'
