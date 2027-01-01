"""Title, level select, congratulations. In the level select the keys use keys_timed, see there."""

from conftest import Level, keys, keys_timed, lcd_dots, screen, start
from test_game import LEVEL_1

TITLE = ["     Block Dude 1600", " Orig. by Brandon Sterner", "    Port by spellbound", "      Press any key"]


def preview(machine, number, top=None):
    """True if the level select shows level number: its number and its zoom view right of 12 dots,
    the door in either blink phase."""
    lines = screen(machine)
    shown = [row[12:] for row in lcd_dots(machine)]
    expected = [[row[12:] for row in Level(number).zoom_dots(top, door=door)] for door in (True, False)]
    return lines[0][:2] == "Lv" and lines[1][:2] == f"{number:02d}" and shown in expected


def test_title_and_break_back_to_basic(title):
    assert screen(title) == TITLE
    keys(title, "break")
    assert title.lcd[1].startswith(">")


def test_level_select_shows_unlocked_levels_only_and_the_door_blinks(title):
    keys_timed(title, "space")
    assert preview(title, 1)
    level = Level(1)
    seen = set()
    for _ in range(10):
        dots = [row[12:] for row in lcd_dots(title.wait(0.1))]
        seen.add(dots == [row[12:] for row in level.zoom_dots(door=False)])
    assert seen == {True, False}
    assert preview(keys_timed(title, "6 right 4 space"), 1), "SPACE does not start"
    assert screen(keys_timed(title, "break")) == TITLE


def test_give_up_goes_to_the_level_select_which_keeps_the_level(game):
    keys_timed(keys(game, LEVEL_1 + " enter"), "break")
    assert preview(game, 2)
    assert preview(keys_timed(game, "8"), 2, top=0)
    assert preview(keys_timed(game, "down"), 2, top=3)
    assert preview(keys_timed(game, "left"), 1)
    assert preview(keys_timed(game, "6 6"), 2)
    assert lcd_dots(keys_timed(game, "enter")) == Level(2).dots()
    assert screen(keys_timed(game, "break break")) == TITLE


def test_the_last_level_leads_to_congratulations_then_the_level_select(make_machine):
    machine = keys(keys_timed(start(make_machine(model="PC-1600"), level_count=1), "space"), "enter")
    done = ["", "     CONGRATULATIONS!", " You completed all levels", "       Press ENTER"]
    assert screen(keys(machine, LEVEL_1)) == done
    assert screen(keys(machine, "4 space")) == done, "only ENTER goes on"
    assert preview(keys_timed(machine, "enter"), 1)
