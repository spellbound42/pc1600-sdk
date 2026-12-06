"""Refresh with * on S3 and X, both variants."""

from conftest import RAM_MODULE, copy_to_s2, cursor_at, format_s2, inverted, screen, start


def test_refresh_reads_s3_again(make_machine, s3):
    machine = start(format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3)))
    machine.key("right space space")
    assert inverted(machine, 13, 1)
    (s3 / "NEW.BAS").write_bytes(b'10 PRINT "NEW"\r\n\x1a')
    machine.key("*")
    assert screen(machine)[0] == "S2:  0 Files|S3:  4 Files"
    assert not inverted(machine, 13, 1) and not inverted(machine, 13, 2)   # marks lost
    assert cursor_at(machine, 13, 1)                                        # line 1


def test_refresh_does_nothing_on_s2(make_machine, s3):
    machine = start(copy_to_s2(format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3)),
                               "HELLO.BAS", "HELLO.BAS"))
    machine.key("space up *")
    assert inverted(machine, 0, 1)                  # the mark stays
