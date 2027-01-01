"""Single rules on free ground: rocks, craters, drifters, crashes, keys."""

import pytest
from conftest import CRAB, HUNTER, MINER, NONE, SAUCER


def jump_at(moon, distance, front, *keys):
    """Jumps when the next obstacle is that far ahead of rover column front. True: no crash."""
    hits = moon.get("hits")
    for _ in range(1000):
        x = moon.get("roverX")
        ahead = [first - x - front for first, width, _ in moon.keep().ahead() if first + width > x]
        if ahead and ahead[0] <= distance:
            break
        moon.wait(0.01)
    moon.down("8", *keys).wait(0.08).up("8").wait(1.6).up(*keys).wait(0.6)
    return moon.get("hits") == hits


@pytest.mark.parametrize("width, key, over", [(8, None, True), (48, None, True), (60, None, False), (60, "6", True)])
def test_crater(way, width, key, over):
    keys = [key] if key else []
    assert jump_at(way.crater(width), 4, 12, *keys) == over


@pytest.mark.parametrize("width, key, over", [(16, None, True), (40, None, False), (40, "6", True)])
def test_rock(way, width, key, over):
    keys = [key] if key else []
    assert jump_at(way.rock(width), 16, 14, *keys) == over


def test_shots_wear_a_rock(way):
    way.rock(40).wait(0.9)
    widths = []
    way.down("space")
    for _ in range(300):
        rocks = [o for o in way.keep().ahead() if o[2] == "rock" and o[0] + o[1] < 156]
        if rocks and rocks[0][1] not in widths:
            widths.append(rocks[0][1])
        elif widths and not rocks:
            break
        way.wait(0.02)
    assert widths == [40, 32, 24, 16, 8]
    assert way.get("hits") == 0


@pytest.mark.parametrize("x", [30, 52, 88])
def test_shots_leave_the_core(way, x):
    way.rock(48, hard=True).down("space")
    least = 99
    while not way.get("hits"):
        rocks = [o for o in way.keep().place(x).ahead() if o[2] == "rock" and o[0] + o[1] < 156]
        if rocks:
            least = min(least, rocks[0][1])
        way.wait(0.03)
    assert least == 16


@pytest.mark.parametrize("x", [30, 37, 38, 52, 70, 88])
@pytest.mark.parametrize("kind, count", [(SAUCER, 1), (HUNTER, 1), (CRAB, 2), (MINER, 1)],
                         ids=["saucer", "hunter", "crab", "miner"])
def test_drifter_drops_its_bombs_under_fire(way, kind, count, x):
    """No drifter can be shot before it has dropped all its bombs, wherever the rover is, and
    standing still is no way out."""
    way.keep().place(x).down("space").wait(0.5)
    way.place(x).drifter(kind)
    seen, before, crater = 0, [NONE] * 6, False
    for _ in range(500):
        bombs = way.keep().bombs()
        seen += sum(old == NONE and new != NONE for old, new in zip(before, bombs))
        before = bombs
        crater = crater or any(o[2] == "crater" for o in way.ahead())
        if way.get("hits"):
            break
        way.wait(0.03)
    assert seen == count
    assert way.get("hits") == 1
    assert crater == (kind == MINER)


@pytest.mark.parametrize("kind, x, key", [
    (SAUCER, 52, "4"), (HUNTER, 52, "4"), (SAUCER, 40, "4"), (SAUCER, 30, "8"), (HUNTER, 30, "8"),
    (CRAB, 52, "6"), (CRAB, 30, "6"), (CRAB, 52, "4"), (CRAB, 88, "4")])
def test_way_out(way, kind, x, key):
    """The right key 0.3 seconds after the first bomb saves the rover."""
    way.keep().place(x).wait(0.3)
    way.place(x).drifter(kind)
    while all(y == NONE for y in way.bombs()):
        way.keep().wait(0.02)
    way.wait(0.3).down(key)
    while way.drifter_there() or any(y != NONE for y in way.bombs()):
        way.keep().wait(0.05)
    assert way.get("hits") == 0


def test_a_crash_costs_a_rover(title):
    moon = title.level(2)
    seen = []
    for _ in range(900):
        rovers = moon.get("rovers")
        if not seen or seen[-1] != rovers:
            seen.append(rovers)
        if not rovers:
            break
        moon.wait(0.1)
    assert seen == [3, 2, 1, 0]
    moon.wait(1.5)
    assert moon.text[0] == "GAME OVER"


@pytest.mark.parametrize("x", [30, 52, 88])
@pytest.mark.parametrize("level", [1, 2, 11, 13, 16])
def test_free_ground_after_a_crash(title, level, x):
    moon = title.level(level)
    hits, least = 0, 99
    while not moon.get("arriving"):
        if moon.word("stationX") == 1000:
            moon.place(x)
        if moon.get("hits") != hits:
            hits = moon.get("hits")
            left = moon.put("rovers", 5).get("left")
            while moon.get("left") == left:
                moon.wait(0.02)
            ahead = [first - 64 for first, width, _ in moon.ahead() if first + width > 56]
            least = min(least, *ahead, 99)
        moon.wait(0.04)
    assert hits > 5
    assert least >= 60


@pytest.mark.parametrize("hold", [0.05, 0.1])
def test_jump_key_during_fire(way, hold):
    way.down("space")
    for n in range(20):
        way.keep().wait(1.75 + 0.0117 * n)
        way.down("8").wait(hold).up("8").wait(0.25)
        assert way.get("jumping"), f"press {n}"


def test_points(way):
    score = way.word("score")
    assert jump_at(way.rock(8), 16, 14)
    assert way.word("score") == score + 50
    way.rock(8).down("space").wait(3).up("space")
    assert way.word("score") == score + 70
