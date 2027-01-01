"""The program POOL: table, pockets, aim, shot, rules. How balls bounce is tested with the block in the SDK."""

import math
import random

import pytest

from conftest import AIMING, BALL, CPU, CUE, OVER, PROJECT, ROLLING

START = [[CUE, 29, 13], [BALL, 78, 13], [BALL, 84, 9], [BALL, 84, 17], [BALL, 90, 5], [BALL, 90, 21]]
MODEF = 0xF86B                              # b0 = BEEP OFF
MAX_X, MAX_Y = 113, 26                      # last place of a ball, the first one is 1
FRAME = 62.5                                # ms


def picture(game):
    return [[int(dot) for dot in row] for row in game.machine.display()["rows"]]


def places(game):
    return [ball[:3] for ball in game.balls]


def panel(game, width=4):
    """In the game the strength is beside the text, at the end the text takes the whole width."""
    return [line[20:20 + width].strip() for line in game.machine.lcd]


def shows_strength(game, strength):
    """At the right of the panel: an upright bar of 8 blocks from the bottom, only the lowest dots of the others."""
    line, none = [5 <= x < 11 for x in range(12)], [False] * 12
    blocks = [row for n in range(8, 0, -1) for row in (none, *[line if n <= strength else none] * 2, line)]
    return [row[144:] for row in picture(game)] == blocks


def play(game, *balls, strength=3, degrees=45):
    """One shot, until all balls rest."""
    game.place(*([*ball, 0, 0] for ball in balls)).aim(degrees, strength).tap("space")
    return game.finish()


# --- Title ---

def title_there(game):
    """The picture, dot by dot."""
    rows = (PROJECT / "title.txt").read_text().splitlines()
    return picture(game) == [[int(dot == "#") for dot in row] for row in rows]


@pytest.mark.parametrize("key", ["space", "enter", "s", "a"])
def test_title(title, key):
    """It waits for any key, which does nothing else. Nothing of the picture is left at the panel."""
    assert title_there(title.machine.wait(2) and title)
    title.end_title(key)
    assert places(title) == START and title.get("phase") == AIMING and title.get("shots") == 0
    assert panel(title) == ["Shot", "0", "Best", "-"] and shows_strength(title, 4)


def test_title_only_once(game):
    game.push("break")
    game.start().frame(2)
    assert places(game) == START and not title_there(game)


def test_title_break(title):
    title.machine.key("break").wait(1)
    assert title.is_basic()


# --- Table and keys ---

def test_new_table(game):
    assert places(game) == START and game.get("phase") == AIMING
    assert panel(game) == ["Shot", "0", "Best", "-"] and shows_strength(game, 4)


def test_picture(game):
    """Cushions, six black pockets, a ball, the line of the aim, strength."""
    game.frame(2)
    rows = picture(game)
    assert all(rows[0][:119]) and all(rows[31][:119]) and all(row[0] and row[118] for row in rows)
    for table in (rows, rows[::-1]):
        for line in (table, [row[118::-1] for row in table]):
            assert [sum(row[:20]) for row in line[1:7]] == [6, 6, 5, 4, 3, 1]
            assert [x for x in range(20, 99) if line[2][x]] == list(range(56, 63)) and not any(line[3][20:99])
    assert [row[78:83] for row in rows[13:18]] == [[0, 1, 1, 1, 0], [1] * 5, [1] * 5, [1] * 5, [0, 1, 1, 1, 0]]
    assert [x for x in range(35, 77) if rows[15][x]] == list(range(35, 77, 4))
    assert shows_strength(game, 4)


def test_strength(game):
    for key, strengths in (("8", [5, 6, 7, 8, 8]), ("2", [7, 6, 5, 4, 3, 2, 1, 1])):
        for strength in strengths:
            assert game.tap(key).get("strength") == strength and shows_strength(game, strength)


def test_turn(game):
    """Tapped it turns by small steps, held it goes faster."""
    angle = lambda: int.from_bytes(game.peek("angle", 2), "little") % 1024
    game.tap("6")
    assert 1 <= angle() <= 2
    game.set("angle", 0, 0).tap("4")
    assert 1022 <= angle() <= 1023
    game.set("angle", 0, 0).machine.send("key-down 6")
    game.frame(20)
    game.machine.send("key-up 6")
    assert 120 < angle() < 220


# --- Aim and shot ---

@pytest.mark.parametrize("strength", [2, 4, 8])
@pytest.mark.parametrize("degrees", [2, -4, 7, 173, 184])
def test_ball_follows_the_aim(game, degrees, strength):
    """No ball in the way: it reaches the place that the line shows. A slow ball strays more, by up to 0.8 dots,
    depending on the frame of the shot (dither)."""
    x, y = (20, 13) if abs(degrees) < 90 else (95, 13)
    game.place([CUE, x, y, 0, 0], [BALL, 5, 1, 0, 0]).aim(degrees, strength).tap("space")
    turn, error = math.radians(round(degrees * 1024 / 360) * 360 / 1024), 0
    for _ in range(300):
        ball = game.frame().balls[0]
        if ball[0] != CUE or ball[3] == ball[4] == 0 or ball[3] * math.cos(turn) < 0 or ball[4] * math.sin(turn) < 0:
            break                           # fallen, at rest, or back from a cushion
        _, atX, atY, *_ = ball
        way = (atX - x) * math.cos(turn) + (atY - y) * math.sin(turn)
        error = max(error, abs((atY - y) * math.cos(turn) - (atX - x) * math.sin(turn)))
    print(f"RES aim {degrees} strength {strength}: {way:.0f} dots, error {error:.2f}")
    assert way > 40 and error < (1 if strength == 2 else 0.7)


def test_roll_out(game):
    """The strength is the speed. Not while it rolls: a second shot, another strength."""
    game.tap("space").tap("space").tap("8")
    assert game.get("phase") == ROLLING and game.get("shots") == 1 and game.get("strength") == 4
    game.finish()
    assert game.get("phase") == AIMING


# --- Pockets ---

@pytest.mark.parametrize("x,y,dx,dy,falls", [
    (10, 10, -3, -3, True), (104, 17, 3, 3, True), (104, 10, 3, -3, True), (10, 17, -3, 3, True),
    # the limits, the same at all corners
    (10, 5, -3, 0, True), (10, 6, -3, 0, False), (10, 22, -3, 0, True), (10, 21, -3, 0, False),
    (104, 5, 3, 0, True), (104, 6, 3, 0, False), (104, 22, 3, 0, True), (104, 21, 3, 0, False),
    (5, 10, 0, -3, True), (6, 10, 0, -3, False), (109, 10, 0, -3, True), (108, 10, 0, -3, False),
    (5, 17, 0, 3, True), (6, 17, 0, 3, False), (109, 17, 0, 3, True), (108, 17, 0, 3, False),
    (55, 10, 0, -3, True), (54, 10, 0, -3, False), (59, 17, 0, 3, True), (60, 17, 0, 3, False)])
def test_pockets(game, x, y, dx, dy, falls):
    game.tap("space")
    game.place([CUE, 80, 13, 0, 0], [BALL, x, y, dx, dy])
    game.frame(6)
    assert (len(game.balls) == 1) == falls


# --- Rules ---

CORNER = [[CUE, 92, 5], [BALL, 102, 15]]    # straight into the corner at the right, below


def test_ball_falls(game):
    play(game, *CORNER, [BALL, 40, 5])
    assert game.get("left") == 1 and game.get("phase") == AIMING and panel(game)[:2] == ["Shot", "1"]


def test_cue_ball_falls(game):
    """It costs a shot, and it is back beside the ball on its spot."""
    play(game, [CUE, 100, 13], [BALL, 30, 13])
    assert places(game) == [[CUE, 36, 13], [BALL, 30, 13]] and panel(game)[:2] == ["Shot", "2"]


def test_ball_is_seen_falling(game):
    game.tap("space")
    game.place([CUE, 57, 5, 0, -3], [BALL, 5, 13, 0, 0])
    frames = [len(game.frame().balls) for _ in range(12)]
    assert 4 <= frames.count(1) <= 8 and frames[-1] == 2


def test_table_cleared(game):
    """The best value: the first one counts, then only a better one. It outlasts a new start."""
    for shots, message, best in ((11, "Record", 12), (12, "Done", 12), (4, "Record", 5)):
        game.set("shots", shots)
        play(game, *CORNER)
        assert game.get("phase") == OVER
        assert panel(game, 6) == [f"Shot{shots + 1:2}", f"Best{best:2}", message, ""]
        assert not any(any(row[120:]) for row in picture(game)[24:]), "nothing of the strength is left"
        game.end_page().push("space").pause()
        assert game.get("phase") == OVER and panel(game, 6)[2:] == [message, "ENTER"], "what shoots goes on"
        game.push("enter").pause()
        assert places(game) == START and panel(game) == ["Shot", "0", "Best", str(best)] and shows_strength(game, 4)
    game.push("break").start().frame(2)
    assert panel(game) == ["Shot", "0", "Best", "5"]


@pytest.mark.parametrize("rolls", [True, False])
def test_break_sets_up_a_new_table(game, rolls):
    """While the balls roll and at rest. On the new table BREAK is the end."""
    game.tap("space").frame(10)
    if not rolls:
        game.finish()
    game.push("break").pause()
    assert places(game) == START and game.get("phase") == AIMING and panel(game)[:2] == ["Shot", "0"]
    assert game.push("break").is_basic()


# --- Sounds ---

def sounds(game, frames):
    """The effects that start within so many frames."""
    names = {game.at[name]: name for name in ("click", "plop", "buzz")}
    found = []
    for _ in range(frames):
        now = names.get(int.from_bytes(game.frame().peek("_sdkEventSound", 2), "little"))
        if now and (not found or found[-1] != now):
            found.append(now)
    return found


@pytest.mark.parametrize("cue,ball,expected", [
    ([60, 13, 3, 0], [70, 13, 0, 0], ["click"]),                # hits
    ([60, 13, .3, 0], [65.5, 13, 0, 0], []),                    # hits gently
    ([20, 13, -2, 0], [70, 13, 0, 0], []),                      # the cushion only
    ([20, 13, 0, 0], [57, 10, 0, -3], ["plop"]),
    ([57, 10, 0, -3], [20, 13, 0, 0], ["buzz"])])
def test_sounds(game, cue, ball, expected):
    game.tap("space")
    game.place([CUE, *cue], [BALL, *ball], [BALL, 100, 13, 0, 0])
    assert sounds(game, 10) == expected


def test_sound_key(game):
    """S switches the sound off and on, on is heard. The end gives BASIC its setting back."""
    is_off = lambda: game.machine.peek(CPU, "memory", MODEF, 1)[0] & 1
    assert not is_off()
    for off, heard in ((1, []), (0, ["plop"]), (1, [])):
        game.machine.send("key-down s")
        assert (sounds(game, 4) if not off else game.frame(4) and []) == heard
        game.machine.send("key-up s")
        assert game.frame(3) and is_off() == off
    game.push("break")
    assert not is_off()


@pytest.mark.parametrize("shots,seconds", [(0, 1.6), (98, 1.0)])
def test_music(game, shots, seconds):
    """The whole fanfare for a record, its end else. Then the game goes on with the keys."""
    game.set("best", 50).set("shots", shots)
    play(game, *CORNER)
    assert game.get("phase") == OVER
    longest = max(game.run_to("gameDraw") for _ in range(20)) / 1000
    print(f"RES music {longest:.2f} s")
    assert seconds * 0.8 < longest < seconds * 1.3
    game.frame(3).push("enter").pause()
    assert places(game) == START and game.get("phase") == AIMING


def test_break_after_the_end(game):
    """The end of the program."""
    play(game, *CORNER)
    assert game.end_page().push("break").is_basic()


def test_break_in_the_music(game):
    """Still in the game: a new table."""
    play(game, *CORNER)
    game.run_to("playMusic")
    game.push("break")
    game.machine.wait(1)
    game.pause()
    assert places(game) == START and game.get("phase") == AIMING and game.get("shots") == 0


def test_enter_does_not_shoot(game):
    game.tap("enter")
    assert game.get("phase") == AIMING and game.get("shots") == 0


# --- Pace and end ---

@pytest.mark.parametrize("seed", range(6))
def test_shots(game, seed):
    """Random shots from the start: the balls stay on the table and come to rest."""
    rng, times, aims, rolls = random.Random(seed), [], [], []
    for shot in range(4):
        game.aim(rng.uniform(-4, 4) if not shot else rng.uniform(0, 360), 8 if not shot else rng.randint(3, 8))
        game.frame()
        for _ in range(3):
            aims.append(game.run_to("sdkFinishFrame") + game.run_to("BREAKCHK"))
        game.tap("space")
        for count in range(500):
            times.append(game.run_to("sdkFinishFrame") + game.run_to("BREAKCHK"))
            assert all(1 <= x < MAX_X + 1 and 1 <= y < MAX_Y + 1 for _, x, y, *_ in game.balls)
            if game.rests:
                break
        rolls.append(count / 16)
        assert game.rests
        if game.get("phase") == OVER:
            break
    late = sum(time > FRAME + 8 for time in times)
    print(f"RES {late} of {len(times)} frames late, longest {max(times):.0f} ms, aim up to {max(aims):.0f} ms, "
          f"shots of {', '.join(f'{r:.1f}' for r in rolls)} s, {len(game.balls)} balls left")
    assert late <= len(times) * 0.1 and max(aims) < FRAME + 8


def test_end_and_second_start(game):
    game.push("break")
    ticks = game.get("sdkTicks")
    game.machine.wait(1)
    assert game.get("sdkTicks") == ticks
    assert game.is_basic()
    game.start().frame(2)
    assert places(game) == START
