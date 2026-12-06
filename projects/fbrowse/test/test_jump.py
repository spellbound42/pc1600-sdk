"""A letter or digit key moves the cursor to the next entry whose name starts with it."""

import pytest

from conftest import RAM_MODULE, copy_to_s2, cursor_at, format_s2, inverted, screen, start

# Created in name order, so the unsorted and the sorted list are the same: rows 1-5.
NAMES = ["1ST", "ALPHA", "BETA", "BRAVO", "CHARLY"]


def browser(make_machine, s3):
    machine = format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))
    for name in NAMES:
        copy_to_s2(machine, "NOTE.TXT", f"{name}.TXT")
    return start(machine)


def left(machine):
    """The left pane below the header line."""
    return [line[:12] for line in screen(machine)[1:3]]


def test_a_letter_jumps_to_the_first_match_below(make_machine, s3):
    machine = browser(make_machine, s3).key("b")
    assert left(machine) == ["ALPHA   .TXT", "BETA    .TXT"]
    assert cursor_at(machine, 0, 2)


def test_the_same_letter_again_goes_to_the_next_match_and_round(make_machine, s3):
    machine = browser(make_machine, s3).key("b b")
    assert left(machine) == ["BETA    .TXT", "BRAVO   .TXT"]
    assert cursor_at(machine, 0, 2)
    machine.key("b")                            # round from the last match to the first
    assert left(machine) == ["BETA    .TXT", "BRAVO   .TXT"]
    assert cursor_at(machine, 0, 1)


def test_the_search_goes_on_from_the_top(make_machine, s3):
    machine = browser(make_machine, s3).key("c a")
    assert left(machine) == ["ALPHA   .TXT", "BETA    .TXT"]
    assert cursor_at(machine, 0, 1)


def test_a_digit_jumps_as_well(make_machine, s3):
    machine = browser(make_machine, s3).key("c 1")
    assert left(machine) == ["1ST     .TXT", "ALPHA   .TXT"]
    assert cursor_at(machine, 0, 1)


def test_no_match_keeps_the_cursor(make_machine, s3):
    machine = browser(make_machine, s3).key("b x")
    assert left(machine) == ["ALPHA   .TXT", "BETA    .TXT"]
    assert cursor_at(machine, 0, 2)


def test_sml_changes_nothing(make_machine, s3):
    # KEYGET gives upper case in FB also after SML
    machine = browser(make_machine, s3).key("sml c")
    assert left(machine) == ["BRAVO   .TXT", "CHARLY  .TXT"]
    assert cursor_at(machine, 0, 2)


def test_marks_stay(make_machine, s3):
    machine = browser(make_machine, s3).key("space c 1")
    assert inverted(machine, 0, 1)              # 1ST, marked before the jumps


def test_the_jump_acts_in_the_active_pane(make_machine, s3):
    machine = browser(make_machine, s3).key("right n")
    assert [line[13:] for line in screen(machine)[1:3]] == ["HELLO   .BAS", "NOTE    .TXT"]
    assert cursor_at(machine, 13, 2)
    assert left(machine) == ["1ST     .TXT", "ALPHA   .TXT"]


@pytest.mark.only("FBD")
def test_subdirectories_count(make_machine, s3):
    (s3 / "GAMES").mkdir()
    machine = start(format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))).key("right n g")
    assert [line[13:] for line in screen(machine)[1:3]] == ["GAMES   /", "DATA    .BIN"]
    assert cursor_at(machine, 13, 1)


@pytest.mark.only("FBD")
def test_an_active_filter_limits_the_jump(make_machine, s3):
    machine = start(format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))).key("right f6")
    machine.type("*.TXT")
    machine.key("h")                            # HELLO.BAS is filtered out
    assert [line[13:] for line in screen(machine)[1:2]] == ["NOTE    .TXT"]
    assert cursor_at(machine, 13, 1)
