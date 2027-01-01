"""The game view: start, rules, scrolling, BREAK."""

from conftest import PLAYER_RIGHT, Level, keys, keys_timed, lcd_dots, passwords, screen

# Solves level 1: carry the blocks to step over the walls, see levels/level01.txt
LEVEL_1 = ("left space left space left left left space left left left left left space "
           "left left left left left")
LEVEL_1_DONE = ["      Level 1 done!", "      Enter Level 2", "      Password: " + passwords()[1],
                "       Press ENTER"]


def test_level_1_starts_in_its_view_and_nothing_blinks(game):
    assert lcd_dots(game) == Level(1).dots()
    assert lcd_dots(game.wait(1)) == Level(1).dots()


def test_turn_walk_and_pick_up(game):
    level = Level(1)
    px, py = level.player
    assert lcd_dots(keys(game, "right")) == level.dots(tile=PLAYER_RIGHT)
    assert lcd_dots(keys(game, "4 4")) == level.dots(player=(px - 1, py))
    level.rows[py][px - 2] = "."
    assert lcd_dots(keys(game, "space")) == level.dots(player=(px - 1, py), carrying=True)


def test_level_1_solved_leads_to_level_2(game):
    assert screen(keys(game, LEVEL_1)) == LEVEL_1_DONE
    assert screen(keys(game, "4 6 space 8")) == LEVEL_1_DONE, "only ENTER goes on"
    assert lcd_dots(keys(game, "enter")) == Level(2).dots()


def test_manual_scroll_stops_one_line_beyond_the_map_and_the_view_stays(game):
    level = Level(1)                    # 24 x 7, view starts at (-1, 3)
    view_x, view_y = level.view
    px, py = level.player
    assert lcd_dots(keys(game, "8")) == level.dots(view=(view_x, view_y - 1))
    assert lcd_dots(keys(game, "8 8 8 8")) == level.dots(view=(view_x, -1))
    assert lcd_dots(keys(game, "2 2 2 2 2 2 3")) == level.dots(view=(-1, level.height - 3))
    assert lcd_dots(keys(game, "left")) == level.dots(view=(-1, level.height - 3), player=(px - 1, py))


# Level 1 from the start: the player at (18, 5) facing left, the view at (-1, 3). "left left" walks
# to (17, 5) and climbs onto the block at (16, 4).

def test_the_view_follows_only_as_far_as_needed(game):
    level = Level(1)
    px, py = level.player
    assert lcd_dots(keys(game, "8 left")) == level.dots(view=(-1, 2), player=(px - 1, py))
    assert lcd_dots(keys(game, "8 8 left")) == level.dots(view=(-1, 1), player=(px - 2, py - 1))


def test_a_falling_player_sees_the_landing(game):
    level = Level(1)
    px, py = level.player
    # from (16, 4) in screen line 3 of view 1: walk to (15, 4), fall to (15, 5); the view follows
    # so that the player stays in line 2, not 3
    assert lcd_dots(keys(game, "left left 8 8 left")) == level.dots(view=(-1, 3), player=(px - 3, py))


def test_5_centres_the_view_and_cursor_up_down_scroll(game):
    level = Level(1)
    view_x, view_y = level.view
    assert lcd_dots(keys(game, "8 8 5")) == level.dots()
    assert lcd_dots(keys(game, "up")) == level.dots(view=(view_x, view_y - 1))
    assert lcd_dots(keys(game, "down")) == level.dots(view=(view_x, view_y))


def test_a_map_that_fits_the_view_does_not_scroll_horizontally(title):
    level = Level(11)                   # 20 x 18, centred: view starts at (-3, ...)
    keys_timed(title, "space p " + " ".join(passwords()[10].lower()) + " enter enter")
    assert lcd_dots(title) == level.dots()
    assert lcd_dots(keys(title, "1")) == level.dots()
    assert lcd_dots(keys(title, "3")) == level.dots()
