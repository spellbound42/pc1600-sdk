"""Marks: SPACE and ALL. A marked name is inverted, checked on its second character."""

from conftest import RAM_MODULE, copy_to_s2, cursor_at, format_s2, inverted, start


def browser(make_machine, s3):
    machine = format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))
    copy_to_s2(machine, "NOTE.TXT", "A.TXT")
    copy_to_s2(machine, "NOTE.TXT", "B.TXT")
    return start(machine)


def test_space_marks_and_moves_down(make_machine, s3):
    machine = browser(make_machine, s3).key("space")
    assert inverted(machine, 1, 1)
    assert not inverted(machine, 1, 2)
    assert cursor_at(machine, 0, 2)


def test_space_again_unmarks(make_machine, s3):
    machine = browser(make_machine, s3).key("space up space")
    assert not inverted(machine, 1, 1)


def test_all_marks_all_files_of_the_active_pane(make_machine, s3):
    machine = browser(make_machine, s3).key("f5")
    assert inverted(machine, 1, 1) and inverted(machine, 1, 2)
    assert inverted(machine, 1, 0) and not inverted(machine, 12, 0)    # device entry, separator
    assert not inverted(machine, 14, 1)


def test_all_unmarks_when_all_are_marked(make_machine, s3):
    machine = browser(make_machine, s3).key("space f5")
    assert inverted(machine, 1, 1) and inverted(machine, 1, 2)
    machine.key("f5")
    assert not inverted(machine, 1, 1) and not inverted(machine, 1, 2)


def test_space_marks_after_a_copy_into_an_empty_pane(make_machine, s3):
    # the empty pane has no file under the cursor; after the copy the cursor is on the new file
    machine = start(format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3)))
    machine.key("right f1 f1 left space")
    assert inverted(machine, 1, 1)
