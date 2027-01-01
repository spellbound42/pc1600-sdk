"""The levels: rules of their lists, and a drive of the autopilot through each in the emulator.

The drives also measure the speed: without shots each frame is on time, with shots the bang of a hit
drifter may take a tick.
"""

import pytest

import model
import pilot

LEVELS = model.levels()
IDS = [f"level{level.number:02d}" for level in LEVELS]
TICKS_PER_FRAME = 6

# These can only come if a drifter before them was shot.
EXTRA_DRIFTERS = {8: [1816, 2088, 2136]}


def test_there_are_16_levels():
    assert len(LEVELS) == 16


@pytest.mark.parametrize("level", LEVELS, ids=IDS)
def test_list(level):
    placed = level.placed()
    assert placed[-1][1].kind == "STATION" and placed[-1][1].gap >= 140
    assert len(level.name) <= 20
    for _, event in placed:
        assert event.gap % 4 == 0 and 0 < event.gap <= 1020
        assert event.width <= 60
        assert event.kind != "ROCK" or event.width % 2 == 0
        assert event.kind != "HARD_ROCK" or (event.width % 2 == 0 and event.width >= 16)


@pytest.mark.parametrize("level", LEVELS, ids=IDS)
def test_room_for_the_drifters(level):
    """No more drifters at the same time than the level allows, else one is left out. A mine needs
    free ground behind its miner."""
    there, extra = [], []
    placed = level.placed()
    for x, event in placed:
        if event.kind in model.KINDS:
            if sum(end > x for end in there) >= level.drifters:
                extra.append(x)
            there.append(x + (172 if event.kind == "HUNTER" else 340))
        if event.kind == "MINER":
            assert min(o - x for o, e in placed if o > x and e.width) >= 180
    assert extra == EXTRA_DRIFTERS.get(level.number, [])


@pytest.mark.parametrize("fire", [False, True], ids=["no_shots", "shots"])
@pytest.mark.parametrize("level", LEVELS, ids=IDS)
def test_can_be_done(title, level, fire):
    moves = pilot.load(level, fire)
    if moves is None:
        assert not fire, "no drive recorded: run test/pilot.py"
        pytest.skip("needs shots")
    moon = title.level(level.number)
    if fire:
        moon.down("space")
    held = set()

    def press(number):
        key, jump = moves[number] if number < len(moves) else (0, False)
        new = {name for name, on in (("4", key == 4), ("6", key == 6), ("8", jump)) if on}
        moon.up(*held - new).down(*new - held)
        held.clear()
        held.update(new)

    left = moon.get("left")
    number = left // model.STEP
    press(number)
    tick, ticks, first = moon.get("sdkTicks"), 0, number
    while not moon.get("arriving"):
        new = moon.get("left")
        if new == left:
            moon.wait(0.01)
            continue
        assert (new - left) & 0xFF == model.STEP, "a frame was missed by the test"
        left, number = new, number + 1
        now = moon.get("sdkTicks")
        tick, ticks = now, ticks + (now - tick & 0xFF)
        press(number)
        assert moon.get("hits") == 0, f"crash at {number * model.STEP} dots"
    press(len(moves))
    late = ticks - (number - first) * TICKS_PER_FRAME
    assert late <= (25 if fire else 1), "the frames take too long"
    moon.up("space").wait(7)
    assert moon.get("hits") == 0
    assert moon.text[0] == ("CONGRATULATIONS!" if level is LEVELS[-1] else "Checkpoint! No crash: +500"
                            if level.number % 4 == 0 else "Station - no crash: +500")
