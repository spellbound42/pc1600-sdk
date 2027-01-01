"""engine2d/edges: an object that has left the field comes back on the other side."""

import pytest

from objects import GROUPS, Thing, World, dots

A = GROUPS[0][0]
FIELDS = [(156, 32), (100, 20), (200, 200)]
SIZES = [(1, 1), (14, 12), (28, 8)]
PART = 0x5A                                 # of a dot, stays as it is


def wrap(agent, field, size, dot, speed):
    """An object at dot, the call and where it is then: left and top dot."""
    world = World(agent)
    world.field(*field)
    before = Thing(world.type(0, width=size[0], height=size[1]), *speed, 3, dots(dot[0]) + PART, dots(dot[1]) + PART,
                   4, 5, 6)
    world.put(A, before)
    agent.call("sdkWrapObject", "B", A)
    after = world.get(A)
    assert (after.x & 0xFF, after.y & 0xFF) == (PART, PART)
    x, y = after.x >> 8, after.y >> 8
    after.x, after.y = before.x, before.y
    assert after == before                  # nothing else changes
    return tuple(place - 256 if place >= 256 - size[axis] else place
                 for axis, place in enumerate((x & 0xFF, y & 0xFF)))


@pytest.mark.parametrize("field", FIELDS)
@pytest.mark.parametrize("size", SIZES)
def test_each_side(agent, field, size):
    """It is seen with one dot at once, and keeps its place along the edge."""
    width, height = size
    right, bottom = field
    assert wrap(agent, field, size, (right, 5), (300, 0)) == (1 - width, 5)
    assert wrap(agent, field, size, (-width, 5), (-300, 0)) == (right - 1, 5)
    assert wrap(agent, field, size, (5, bottom), (0, 300)) == (5, 1 - height)
    assert wrap(agent, field, size, (5, -height), (0, -300)) == (5, bottom - 1)


@pytest.mark.parametrize("field", FIELDS)
def test_corners(agent, field):
    right, bottom = field
    assert wrap(agent, field, (7, 5), (right, bottom), (300, 300)) == (-6, -4)
    assert wrap(agent, field, (7, 5), (-7, bottom), (-300, 300)) == (right - 1, -4)
    assert wrap(agent, field, (7, 5), (-7, -5), (-1, -1)) == (right - 1, bottom - 1)


@pytest.mark.parametrize("field", FIELDS)
def test_inside_nothing_changes(agent, field):
    """Also with one dot left in the field."""
    right, bottom = field
    for dot in ((5, 5), (-6, 5), (right - 1, 5), (5, -4), (5, bottom - 1), (-6, -4), (right - 1, bottom - 1)):
        for speed in ((300, 300), (-300, -300)):
            assert wrap(agent, field, (7, 5), dot, speed) == dot


def test_fast_object(agent):
    """Far beyond the edge, it does not matter how far."""
    assert wrap(agent, (156, 32), (7, 5), (170, 5), (30 * 256, 0)) == (-6, 5)
    assert wrap(agent, (156, 32), (7, 5), (-20, 5), (-30 * 256, 0)) == (155, 5)
