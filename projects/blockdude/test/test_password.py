"""Kept level and passwords. In the level select the keys use keys_timed, see conftest."""

from conftest import call, keys, keys_timed, passwords, screen
from test_game import LEVEL_1
from test_screens import preview


def typed(password):
    return " ".join(password.lower())


def test_the_unlocked_level_is_kept_for_the_next_call(game):
    keys_timed(keys(game, LEVEL_1 + " enter"), "break break")
    keys(game, "break")                         # back to BASIC
    assert preview(keys_timed(call(game), "space"), 2)


def test_break_after_a_level_leads_to_the_level_select(game):
    assert preview(keys_timed(keys(game, LEVEL_1), "break"), 2)


def test_a_password_unlocks_and_selects_its_level(title):
    keys_timed(title, "space p " + typed(passwords()[5]))
    assert screen(title)[3] == "Password: " + passwords()[5]
    assert preview(keys_timed(title, "enter"), 6)
    assert preview(keys_timed(title, "6"), 6)
    assert preview(keys_timed(title, "4"), 5)


def test_cl_bs_a_wrong_password_and_break(title):
    password = passwords()[2]
    keys_timed(title, "space p a cl")
    assert screen(title)[3] == "Password: _"
    keys_timed(title, "x " + typed(password) + " bs")
    assert screen(title)[3] == "Password: X" + password[:3] + "_"
    keys_timed(title, "enter")
    assert screen(title)[3] == "Invalid password"
    assert preview(title.wait(1), 1)
    assert preview(keys_timed(title, "p " + typed(password) + " break 6"), 1)


def test_the_password_is_shown_only_when_the_level_is_new(game):
    keys_timed(keys(game, LEVEL_1 + " enter"), "break left enter")     # level 1 again
    assert screen(keys(game, LEVEL_1))[2] == ""
    assert screen(game)[3] == "       Press ENTER"
