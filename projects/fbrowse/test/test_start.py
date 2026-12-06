"""Start layouts: which devices the panes show after CALL &C0C5."""

from conftest import RAM_MODULE, copy_to_s2, format_s2, inverted, menu_line, screen, start


def test_s2_left_s3_right(make_machine, s3):
    machine = format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))
    copy_to_s2(machine, "NOTE.TXT", "A.TXT")
    copy_to_s2(machine, "NOTE.TXT", "B.TXT")
    assert screen(start(machine)) == [
        "S2:  2 Files|S3:  3 Files",
        "A       .TXT|DATA    .BIN",
        "B       .TXT|HELLO   .BAS",
        menu_line(machine),
    ]


def test_menu_inverts_the_labels_only(make_machine, s3):
    machine = start(format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3)))
    keys = 6 if machine.variant.name == "FBD" else 5                       # CPY ... ALL, FLT
    labels = {x for k in range(keys) for x in range(1 + 4 * k, 4 + 4 * k)}
    assert [x for x in range(26) if inverted(machine, x, 3)] == sorted(labels)


def test_empty_s2_and_no_s3(make_machine):
    machine = format_s2(make_machine(slot_2=RAM_MODULE))
    assert screen(start(machine))[:2] == [
        "S2:  0 Files|<no device>",
        "<no files>  |<F4: DEV>",
    ]


def test_no_module_in_s2(make_machine):
    assert screen(start(make_machine()))[0] == "S2: no media|<no device>"


def test_x_when_no_s3(make_machine, floppy):
    machine = format_s2(make_machine(slot_2=RAM_MODULE, printer="CE-1600P")).floppy(floppy)
    assert screen(start(machine))[:2] == [
        "S2:  0 Files|X:   0 Files",
        "<no files>  |<no files>",
    ]


def test_a_ce1600f_leaves_fewer_entries(make_machine, s3, floppy, variant):
    # the entries end below the work area of the CE-1600F, FB at least 32 per pane, FBD 128
    for n in range(variant.max_entries + 1 - 3):
        (s3 / f"F{n:03}.TXT").write_bytes(b"X\r\n\x1a")
    machine = format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3, printer="CE-1600P"))
    header = screen(start(machine.floppy(floppy)))[0]
    assert header.startswith("S2:  0 Files|S3:") and header.endswith(" Files")
    assert variant.min_entries <= int(header[16:19]) <= variant.max_entries
    assert screen(machine.key("right " + "down " * variant.max_entries))[2].endswith("<truncated>")


def test_more_files_than_fit(make_machine, s3, variant):
    for n in range(variant.max_entries + 1 - 3):
        (s3 / f"F{n:03}.TXT").write_bytes(b"X\r\n\x1a")
    machine = format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))
    assert screen(start(machine))[0] == f"S2:  0 Files|S3:{variant.max_entries:3} Files"
