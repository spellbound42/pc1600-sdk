"""Title picture, choice of the level, texts between the levels, pause, end."""

import model
import pytest
from conftest import PROJECT


GAME, GOD = "MOON ROVER", "GOD MODE"
NAMES = [f"Level {level.number:02d} {level.name}" for level in model.levels()]


ARROWS = ["...#...#...",
          "..##...##..",
          ".###...###.",
          "####...####",
          ".###...###.",
          "..##...##..",
          "...#...#..."]


def shows(moon, number, head=GAME, sound=True):
    """The choice of the level, with the arrows between its text."""
    text = moon.text
    rows = ["".join("#" if int(dot) else "." for dot in row[66:77]) for row in moon.machine.display()["rows"][16:23]]
    return (text[:2] == [head, NAMES[number - 1]] and text[2].startswith("Checkpoint:") and rows == ARROWS
            and text[2].endswith(" Start:ENTER")
            and text[3] == f"Pause:P {'Mute' if sound else 'Sound'}:S End:BREAK")


def test_heading(title):
    """Reversed over the whole line, the text in the middle."""
    rows = [[int(dot) for dot in row] for row in title.machine.display()["rows"]]
    assert rows[7] == [1] * 156
    assert title.machine.lcd[0] == "MOON ROVER".center(26).replace(" ", "\\xDB")


def test_choice_and_end(title):
    assert shows(title, 1)
    title.tap("right").tap("left").tap("7")
    assert shows(title, 1)
    title.tap("break", 2)
    assert title.basic_works()


def test_choice_with_the_keys_of_the_drive(title):
    title.tap("g").tap("6")
    assert title.get("level") == 1
    assert title.tap("4").get("level") == 0


def test_sound_key(title):
    """The label says what the key does. The choice and the drive share the setting."""
    assert shows(title.tap("s"), 1, sound=False)
    title.level(1).wait(1)
    assert title.get("soundOff")
    title.tap("s").tap("break", 1)
    assert shows(title, 1)


def test_start(title):
    assert shows(title.tap("space"), 1), "SPACE shoots, it does not start"
    title.tap("enter")
    assert title.word("stationX") != 0 and title.get("rovers") == 3 and not shows(title, 1)


def finish(moon, number, rovers, hits=0, score=0):
    """Drives level number and arrives with these values."""
    moon.level(number)
    while not moon.get("arriving"):
        moon.put("rovers", 5).wait(0.5)
    return moon.put("rovers", rovers).put("hits", hits).put("score", score & 0xFF, score >> 8).wait(9)


def count(before, after):
    """The rovers as the screen shows them."""
    return f"{before}+{after - before}" if after > before else f"{after}"


def test_a_station_opens_no_level(title):
    finish(title, 1, 2, hits=1, score=70)
    assert title.text == ["Station reached", "Score    70   Rovers 2", NAMES[1], "Press ENTER"]
    title.tap("break", 1)
    assert shows(title, 1)
    assert shows(title.tap("right"), 1)


def test_a_checkpoint_opens_the_next_stage(title):
    finish(title, 4, 2, hits=1, score=70)
    assert title.text == ["Checkpoint reached", "Score    70   Rovers 2+1", NAMES[4], "Press ENTER"]
    title.tap("break", 1)
    assert shows(title, 5)
    assert shows(title.tap("right"), 5)
    assert shows(title.tap("left"), 1)
    assert shows(title.tap("left"), 1)
    title.tap("break", 2)
    assert title.basic_works()
    assert shows(title.call(), 5), "lost by another CALL"


def test_an_old_checkpoint_takes_nothing_away(title):
    finish(title, 8, 3).tap("break", 1)
    assert shows(title, 9)
    finish(title, 4, 3).tap("break", 1)
    assert shows(title, 5)
    assert shows(title.tap("right").tap("right"), 9)


@pytest.mark.parametrize("number, hits, before, after", [
    (3, 0, 2, 2),           # nothing in the first stage
    (4, 0, 1, 3),           # filled up
    (8, 0, 1, 3),           # one for the level, one to fill up
    (4, 0, 4, 4),           # more are kept
    (5, 0, 2, 3),
    (5, 0, 5, 5),
    (5, 1, 2, 2),
    (8, 0, 3, 4),
])
def test_rovers_at_a_station(title, number, hits, before, after):
    finish(title, number, before, hits)
    head = {(0, 0): "Checkpoint! No crash: +500", (0, 1): "Checkpoint reached",
            (1, 0): "Station - no crash: +500", (1, 1): "Station reached"}[number % 4 != 0, hits]
    score = 0 if hits else 500
    assert title.text == [head, f"Score {score:5d}   Rovers {count(before, after)}", NAMES[number], "Press ENTER"]
    title.tap("enter", 0.5)
    assert title.get("rovers") == after and title.get("level") == number


@pytest.mark.parametrize("score, hits, rovers, total, left", [
    (100, 1, 2, 2100, 2),
    (100, 0, 2, 3600, 3),
    (64000, 1, 5, 65000, 5),
])
def test_last_station(title, score, hits, rovers, total, left):
    finish(title, 16, rovers, hits, score)
    assert title.text == ["CONGRATULATIONS!", "All 16 stations reached!", f"Score {total:5d}   Rovers {count(rovers, left)}",
                          "Press ENTER"]
    title.tap("enter", 1)
    assert shows(title, 1)


@pytest.mark.parametrize("number, heading", [(1, "Station reached"), (16, "CONGRATULATIONS!")])
def test_only_enter_goes_on_after_a_drive(title, number, heading):
    finish(title, number, 2, hits=1)
    for key in ("space", "8", "4", "6", "p"):
        assert title.tap(key).text[0] == heading, f"{key} skips the screen"
    assert title.tap("enter", 1).text[0] != heading


def test_rapid_fire_does_not_skip_game_over(title):
    title.level(1).wait(1).put("rovers", 1)
    for _ in range(300):                        # into the first crater
        if title.text[3] == "Press ENTER":
            break
        title.wait(0.1)
    assert title.text[0] == "GAME OVER" and title.text[3] == "Press ENTER"
    for key in ("space", "enter", "space", "break", "space"):   # in the first second these two do not count either
        title.tap(key, 0.05)
    assert title.wait(1).text[0] == "GAME OVER"
    assert shows(title.tap("enter", 1), 1)


def test_god_mode(title):
    title.tap("g")
    assert shows(title, 1, GOD)
    for number in range(2, 17):
        assert shows(title.tap("right", 0.3), number, GOD)
    assert shows(title.tap("right"), 16, GOD)
    title.level(2)
    while not title.get("arriving"):
        title.wait(0.5)
    assert title.get("rovers") == 3 and title.get("hits") > 5
    title.wait(8).tap("break", 1)
    assert shows(title, 3, GOD)
    assert shows(title.tap("g"), 1), "the god mode opened a level"


def test_cheat(title):
    """C: a game at level 13 with 5 rovers, once. It opens no checkpoint."""
    title.tap("c")
    assert title.get("level") == 12 and title.get("rovers") == 5
    assert shows(title.tap("break", 1), 1)
    assert shows(title.tap("right"), 1)
    assert title.tap("enter").get("level") == 0 and title.get("rovers") == 3


def test_no_cheat_in_the_god_mode(title):
    assert shows(title.tap("g").tap("c"), 1, GOD)


def test_game_over_goes_back_to_the_checkpoint(title):
    title.level(7)
    for _ in range(200):
        if title.text[0] == "GAME OVER":
            break
        title.wait(0.5)
    title.wait(1)
    assert title.text[1] == NAMES[6]
    title.tap("enter", 1)
    assert shows(title, 5)


def test_pause(way):
    way.tap("p")
    assert way.text[0].startswith("PAUSE")
    left = way.get("left")
    assert way.wait(1).get("left") == left
    way.tap("8", 0.4)
    assert way.get("left") != left and not way.get("jumping")


def test_pause_does_not_end_at_once_with_a_key_of_the_drive(way):
    """The player may still be using it."""
    way.keep().tap("p", 0.1)
    for key in ("space", "8", "4", "p", "enter", "break"):
        way.tap(key, 0.05)
    assert way.wait(1).text[0].startswith("PAUSE")
    assert not way.keep().tap("enter", 0.3).text[0].startswith("PAUSE")


def test_break_in_the_pause(way):
    way.tap("p", 1.2).tap("break", 0.5)
    assert shows(way, 1)


def test_station_drives(title):
    """The keys do not count while the rover is in the station."""
    title.level(1).down("8", "space", "4").wait(0.6)
    assert not title.get("jumping") and title.get("roverX") == 52


def shows_picture(moon):
    dots = (PROJECT / "title.txt").read_text().split()
    return ["".join("#" if int(dot) else "." for dot in row) for row in moon.machine.display()["rows"]] == dots


def test_picture(picture):
    assert shows_picture(picture)
    picture.tap("enter")
    assert shows(picture, 1)


def test_second_start(picture):
    """The picture comes again until a drive has used its memory."""
    picture.tap("enter").tap("break", 2).call()
    assert shows_picture(picture)
    picture.tap("enter").level(1).wait(1)
    picture.tap("break", 1).tap("break", 2).call()
    assert shows(picture, 1)


def test_break_in_the_picture_ends(picture):
    assert picture.tap("break", 2).basic_works()
    assert shows_picture(picture.call()), "nothing has drawn over it yet"


def hills():
    """The hills as main.c builds them: rows 1 (high) to 6 of the LCD line, 256 columns."""
    seed, row, rising, rows = 0x1600, 6, True, []
    for n in range(0, 256, 4):
        rows += [row] * 4
        if rising:
            row -= 1
            if row < 4:
                if row > 1:
                    seed ^= seed << 7 & 0xFFFF
                    seed ^= seed >> 9
                    seed ^= seed << 8 & 0xFFFF
                rising = row > 1 and (seed >> 8) & 3 != 0
        else:
            row += 1
            rising = row == 6
        if n + 3 >= 232 and row != 6:
            rising = False
    return rows


def test_hills(way):
    expected = hills()
    assert set(expected) == {1, 2, 3, 4, 5, 6}
    assert list(way.bytes("hills", 256)) == [1 << row for row in expected]
    way.tap("p")                            # stands still
    first, rows = way.bytes("hills", 257)[256], way.machine.display()["rows"]
    shown = [x for x in range(156) if int(rows[8 + expected[(first + x) & 0xFF]][x])]
    assert len(shown) == 156
