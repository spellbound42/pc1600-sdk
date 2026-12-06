"""DEL and REN with their dialogs. Most tests work on S3, so the effect shows in the host folder."""

from conftest import RAM_MODULE, copy_to_s2, format_s2, host_files, screen, start


def browser(make_machine, s3):
    """FB with the cursor on DATA.BIN, the first file of S3 in the right pane."""
    machine = format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))
    return start(machine).key("right")


def test_delete_asks_and_deletes_the_file_under_the_cursor(make_machine, s3):
    machine = browser(make_machine, s3).key("f2")
    assert screen(machine)[2:] == ["Delete DATA.BIN?", " YES                 ESC"]
    machine.key("f1")
    assert host_files(machine, s3) == ["HELLO.BAS", "NOTE.TXT"]
    assert screen(machine)[0] == "S2:  0 Files|S3:  2 Files"


def test_delete_takes_the_marked_files(make_machine, s3):
    machine = browser(make_machine, s3).key("space space f2")
    assert screen(machine)[2] == "Delete 2 files?"
    machine.key("f1")
    assert host_files(machine, s3) == ["NOTE.TXT"]


def test_esc_keeps_the_files(make_machine, s3):
    machine = browser(make_machine, s3).key("f2 f6")
    assert host_files(machine, s3) == ["DATA.BIN", "HELLO.BAS", "NOTE.TXT"]


def test_a_protected_file_is_not_deleted(make_machine, s3):
    machine = format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))
    copy_to_s2(machine, "NOTE.TXT", "A.TXT")
    machine.type('SET"S2:A.TXT","P"').wait(1)
    machine = start(machine).key("f2 f1")
    assert screen(machine)[2] == "A.TXT: protected"
    assert screen(machine)[3].startswith(" OK")
    machine.key("f1")
    assert screen(machine)[:2] == ["S2:  1 File |S3:  3 Files", "A       .TXT|DATA    .BIN"]


def test_rename_offers_the_old_name_and_renames(make_machine, s3):
    machine = browser(make_machine, s3).key("f3")
    assert screen(machine)[2:] == ["New name: DATA.BIN", "                     ESC"]
    machine.key("cl").type("PROG.BIN")
    assert host_files(machine, s3) == ["HELLO.BAS", "NOTE.TXT", "PROG.BIN"]


def test_backspace_edits_the_name(make_machine, s3):
    machine = browser(make_machine, s3).key("f3 bs bs bs").type("TXT")
    assert "DATA.TXT" in host_files(machine, s3)


def test_rename_to_an_existing_name_is_refused(make_machine, s3):
    machine = browser(make_machine, s3).key("f3 cl").type("NOTE.TXT")
    assert screen(machine)[2] == "NOTE.TXT: exists"
    assert host_files(machine, s3) == ["DATA.BIN", "HELLO.BAS", "NOTE.TXT"]


def test_rename_refuses_wildcards(make_machine, s3):
    machine = browser(make_machine, s3).key("f3 cl").type("A*")
    assert screen(machine)[2] == "A*: invalid name"
