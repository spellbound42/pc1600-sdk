"""CPY: copy to the device of the other pane. Byte exact checks go through S3, the host folder."""

import os

from conftest import RAM_MODULE, copy_to_s2, format_s2, host_bytes, host_files, inverted, menu_line, screen, start


def browser(make_machine, s3, slot_2=RAM_MODULE):
    machine = make_machine(slot_2=slot_2, host_drive=s3)
    return format_s2(machine) if slot_2 else machine


def test_copy_s3_to_s2_and_back_is_byte_exact(make_machine, s3):
    originals = {"A1000.BIN": os.urandom(1000), "A512.BIN": os.urandom(512)}
    for name, data in originals.items():
        (s3 / name).write_bytes(data)
    machine = start(browser(make_machine, s3)).key("right space space f1")
    assert screen(machine)[2] == "Copy 2 files to S2:?"
    machine.key("f1")
    assert [line[:12] for line in screen(machine)[:3]] == ["S2:  2 Files", "A1000   .BIN", "A512    .BIN"]
    machine.key("up up space space f2 f1")  # the copy took the marks: mark again, delete on S3
    assert host_files(machine, s3) == ["DATA.BIN", "HELLO.BAS", "NOTE.TXT"]
    machine.key("left f5 f1 f1")            # copy both back from S2
    for name, data in originals.items():
        assert host_bytes(machine, s3 / name) == data


def test_copy_s3_to_x_and_back_is_byte_exact(make_machine, s3, floppy):
    # the data of FB stays out of the work area of the CE-1600F
    data = os.urandom(1000)
    for name in ("DATA.BIN", "HELLO.BAS", "NOTE.TXT"):
        (s3 / name).unlink()
    (s3 / "A1000.BIN").write_bytes(data)
    machine = format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3, printer="CE-1600P"))
    machine = start(machine.floppy(floppy)).key("f4")       # X on the left
    machine.key("right f1 f1")
    assert screen(machine)[:2] == ["X:   1 File |S3:  1 File", "A1000   .BIN|A1000   .BIN"]
    machine.key("f2 f1")                    # delete on S3, copy back from X
    assert host_files(machine, s3) == []
    machine.key("left f1 f1")
    assert host_bytes(machine, s3 / "A1000.BIN") == data


def test_existing_target_asks_and_no_skips(make_machine, s3):
    machine = browser(make_machine, s3)
    copy_to_s2(machine, "HELLO.BAS", "NOTE.TXT")
    machine = start(machine).key("right down down f1 f1")
    assert screen(machine)[2:] == ["Replace NOTE.TXT?", " YES NO  ALL         ESC"]
    machine.key("f2")
    assert screen(machine)[0].startswith("S2:  1 File |")
    machine.key("left f1 f1")               # back to S3: NOTE.TXT on S2 still holds HELLO.BAS
    machine.key("f1")
    assert host_bytes(machine, s3 / "NOTE.TXT") == (s3 / "HELLO.BAS").read_bytes()


def test_existing_target_with_a_full_8_3_name(make_machine, s3):
    # the longest question: "Replace " + 12 characters + "?", within the 26 columns
    for name in ("DATA.BIN", "HELLO.BAS", "NOTE.TXT"):
        (s3 / name).unlink()
    (s3 / "LONGNAME.TXT").write_bytes(b"new")
    machine = browser(make_machine, s3)
    copy_to_s2(machine, "LONGNAME.TXT", "LONGNAME.TXT")
    machine = start(machine).key("right f1 f1")
    assert screen(machine)[2:] == ["Replace LONGNAME.TXT?", " YES NO  ALL         ESC"]
    assert not any(inverted(machine, x, 2) for x in range(26))
    machine.key("f1")
    assert screen(machine)[3] == menu_line(machine)
    assert screen(machine)[0].startswith("S2:  1 File |")


def test_all_replaces_without_further_questions(make_machine, s3):
    machine = browser(make_machine, s3)
    copy_to_s2(machine, "NOTE.TXT", "DATA.BIN")
    copy_to_s2(machine, "NOTE.TXT", "HELLO.BAS")
    machine = start(machine).key("f5 f1 f1")
    assert screen(machine)[2] == "Replace DATA.BIN?"
    machine.key("f3")
    assert screen(machine)[3] == menu_line(machine)
    assert host_files(machine, s3) == ["DATA.BIN", "HELLO.BAS", "NOTE.TXT"]
    assert host_bytes(machine, s3 / "HELLO.BAS") == (s3 / "NOTE.TXT").read_bytes()


def test_no_target_device(make_machine):
    machine = format_s2(make_machine(slot_2=RAM_MODULE))
    copy_to_s2_free = machine.type('SAVE"S2:P.BAS"').wait(1)
    machine = start(copy_to_s2_free).key("f1")
    assert screen(machine)[2] == "Copy: no target device"


def test_copied_and_declined_files_lose_their_mark(make_machine, s3):
    machine = browser(make_machine, s3)
    copy_to_s2(machine, "HELLO.BAS", "NOTE.TXT")
    machine = start(machine).key("right f5 f1 f1")
    assert screen(machine)[2] == "Replace NOTE.TXT?"
    machine.key("f2")                       # NO for NOTE.TXT, DATA.BIN and HELLO.BAS are copied
    assert not inverted(machine, 14, 1) and not inverted(machine, 14, 2)
    machine.key("down down")                # NOTE.TXT in the last line
    assert screen(machine)[2].endswith("|NOTE    .TXT") and not inverted(machine, 14, 2)
