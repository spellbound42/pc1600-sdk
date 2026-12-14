"""The zoom-out: view, blinking door, scrolling, back to the game. In the zoom the keys use
keys_timed, see there."""

from conftest import Level, keys, keys_timed, lcd_dots
from test_game import LEVEL_1


def test_mode_opens_the_zoom_and_the_door_blinks(game):
    level = Level(1)
    assert lcd_dots(keys_timed(game, "mode")) == level.zoom_dots()
    seen = set()
    for _ in range(10):
        dots = lcd_dots(game.wait(0.1))
        seen.add("on" if dots == level.zoom_dots() else "off" if dots == level.zoom_dots(door=False) else "?")
    assert seen == {"on", "off"}


def test_zoom_scrolls_4_lines_up_to_the_map_edges(game):
    keys(game, LEVEL_1 + " space")
    level = Level(2)                    # 11 lines: top 0 or 3
    assert level.zoom_top() == 3

    for names, top in [("mode", 3), ("8", 0), ("up", 0), ("down", 3), ("2", 3)]:
        dots = lcd_dots(keys_timed(game, names))
        assert dots in (level.zoom_dots(top=top), level.zoom_dots(top=top, door=False)), names


def test_zoom_ignores_game_keys_and_break_goes_back_to_the_game(game):
    level = Level(1)
    assert lcd_dots(keys_timed(game, "mode 4 space 1")) in (level.zoom_dots(), level.zoom_dots(door=False))
    assert lcd_dots(keys_timed(game, "break")) == level.dots()
    assert lcd_dots(keys_timed(game, "mode mode")) == level.dots()
