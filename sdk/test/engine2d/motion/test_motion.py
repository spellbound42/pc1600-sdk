"""engine2d/motion: thrust in a heading, friction, and whether a group is at rest."""

from dataclasses import replace

import pytest

from objects import COUNT, GROUPS, HEADING_X, HEADING_Y, Thing, World

A = GROUPS[0][0]
BEFORE = Thing(0x1234, 700, -900, 3, 0x1111, 0x2222, 4, 5, 6)
SPEEDS = [0, 1, 2, 15, 16, 17, 255, 256, 257, 2032, 3839, 32767]


@pytest.fixture
def world(agent):
    return World(agent)


# ── sdkAccelerateObject ────────────────────────────────────────────────

@pytest.mark.parametrize("amount", [0, 1, 4, 8, 127, -1, -8, -128])
def test_accelerate_in_all_headings(world, amount):
    """It adds to the speed, nothing else changes."""
    for heading in range(16):
        world.put(A, BEFORE)
        world.agent.call("sdkAccelerateObject", "BBb", A, heading, amount)
        dx, dy = (int(table[heading] * amount / 8) for table in (HEADING_X, HEADING_Y))
        assert world.get(A) == replace(BEFORE, dx=BEFORE.dx + dx, dy=BEFORE.dy + dy), heading


def test_eight_is_a_speed_of_one(world):
    world.put(A, Thing())
    world.agent.call("sdkAccelerateObject", "BBb", A, 3, 8)
    assert world.get(A) == Thing(dx=HEADING_X[3], dy=HEADING_Y[3])


@pytest.mark.parametrize("heading", [0, 5, 14])
def test_backwards_takes_it_back(world, heading):
    world.put(A, BEFORE)
    for amount in (13, -13):
        world.agent.call("sdkAccelerateObject", "BBb", A, heading, amount)
    assert world.get(A) == BEFORE


# ── sdkApplyFriction ───────────────────────────────────────────────────

def slower(speed, friction):
    size = abs(speed)
    size = max(0, size - (size >> friction) - 1)
    return size if speed > 0 else -size


@pytest.mark.parametrize("friction", [1, 4, 6, 15])
def test_friction(world, friction):
    """The same in all directions, nothing else changes."""
    for n, speed in enumerate(SPEEDS):
        other = SPEEDS[-1 - n]
        for dx, dy in ((speed, other), (-speed, other), (speed, -other), (-speed, -other)):
            before = replace(BEFORE, dx=dx, dy=dy)
            world.put(A, before)
            world.agent.call("sdkApplyFriction", "BBB", A, friction, 0)
            assert world.get(A) == replace(before, dx=slower(dx, friction), dy=slower(dy, friction))


@pytest.mark.parametrize("rest", [1, 16, 255])
def test_rest(world, rest):
    """It stops only if it is slower in both directions."""
    for dx, dy, stops in ((rest - 1, 1 - rest, True), (1 - rest, 0, True), (rest, 0, False), (0, -rest, False),
                          (rest - 1, rest, False), (-rest, 1 - rest, False)):
        world.put(A, replace(BEFORE, dx=dx, dy=dy))
        world.agent.call("sdkApplyFriction", "BBB", A, 6, rest)
        after = world.get(A)
        assert (after.dx, after.dy) == ((0, 0) if stops else (slower(dx, 6), slower(dy, 6))), (dx, dy)


@pytest.mark.parametrize("dx,dy", [(300, -200), (-40, 0), (0, 5)])
def test_it_rolls_out(world, dx, dy):
    """Without rest too, and it never turns back."""
    world.put(A, Thing(dx=dx, dy=dy))
    for _ in range(200):
        world.agent.call("sdkApplyFriction", "BBB", A, 4, 0)
        thing = world.get(A)
        assert thing.dx * dx >= 0 and thing.dy * dy >= 0
        if not (thing.dx or thing.dy):
            return
    assert False, thing


# ── sdkIsGroupAtRest ───────────────────────────────────────────────────

@pytest.mark.parametrize("group", range(3))
def test_group_at_rest(world, group):
    """Only the objects of the group count, and only those that exist."""
    at_rest = lambda: world.agent.call("sdkIsGroupAtRest", "B", group).ret_bool
    address = world.type(0)
    for index in range(COUNT):
        world.put(index, Thing(0, 5, 5) if index in GROUPS[group] else Thing(address, 5, 5))
    assert at_rest()                        # all are free
    for index in GROUPS[group]:
        world.put(index, Thing(address))
    assert at_rest()
    for index in GROUPS[group]:
        for dx, dy in ((1, 0), (0, 1), (-1, 0), (0, -256), (256, -256)):
            world.put(index, Thing(address, dx, dy))
            assert not at_rest()
        world.put(index, Thing(address))
