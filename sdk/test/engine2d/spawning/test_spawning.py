"""engine2d/spawning: what appears when and where."""

import struct

import pytest

from objects import GROUPS, Numbers, Thing, World, dots

FIRST, SECOND, THIRD = range(3)
SEED = 0x1600
SPAWN = "<HBHhhBB"
ENTRIES = 4                                 # of a table in the stub


class Spawning(World):
    def __init__(self, agent):
        super().__init__(agent)
        agent.call("sdkSetRandomSeed", "H", SEED)
        agent.call("sdkResetSpawning")

    def table(self, number, *entries):
        """entries: (every, group, type, x, y, spread x, spread y)"""
        size = struct.calcsize(SPAWN)
        data = b"".join(struct.pack(SPAWN, *entry) for entry in entries).ljust(ENTRIES * size, b"\0")
        self.agent.poke(self.agent.address("spawns") + number * ENTRIES * size, data)

    def frames(self, count=1, number=0):
        self.agent.call("sdkSpawnObjects", "BH", number, count, timeout=60)
        return self

    def clear(self):
        self.agent.call("sdkResetEngine2D")


@pytest.fixture
def world(agent):
    return Spawning(agent)


@pytest.mark.parametrize("every", [1, 2, 7])
def test_every_so_many_frames(world, every):
    world.table(0, (every, SECOND, world.type(0), 0, 0, 0, 0))
    seen = []
    for frame in range(1, 23):
        if world.frames().group(SECOND):
            seen.append(frame)
            world.clear()
    assert seen == list(range(every, 23, every))


@pytest.mark.parametrize("every", [255, 256, 1000, 65535])
def test_long_times(world, every):
    world.table(0, (every, SECOND, world.type(0), 0, 0, 0, 0))
    assert not world.frames(every - 1).group(SECOND)
    assert len(world.frames().group(SECOND)) == 1


def test_object_as_its_type_says(world):
    address = world.type(3, dx=70, dy=-80, life=9, every=4)
    world.table(0, (1, THIRD, address, dots(-8), 0x1234, 0, 0))
    assert world.frames().group(THIRD) == [Thing(address, 70, -80, 9, dots(-8), 0x1234, 0, 4, 0)]


def test_each_entry_has_its_time(world):
    types = [world.type(n) for n in range(3)]
    world.table(0, *((every, group, types[n], 0, 0, 0, 0)
                     for n, (every, group) in enumerate(((2, SECOND), (3, SECOND), (5, FIRST)))))
    world.frames(6)
    assert [thing.type for thing in world.group(SECOND)] == [types[n] for n in (0, 1, 0, 0, 1)]
    assert [thing.type for thing in world.group(FIRST)] == [types[2]]


def test_tables_share_the_clock(world):
    """The second table after some frames of the first one."""
    world.table(0)
    world.table(1, (5, FIRST, world.type(0), 0, 0, 0, 0))
    world.frames(3).frames(1, 1)
    assert not world.group(FIRST)
    assert world.frames(1, 1).group(FIRST)


def test_reset_starts_the_clock(world):
    world.table(0, (5, FIRST, world.type(0), 0, 0, 0, 0))
    world.frames(3).agent.call("sdkResetSpawning")
    assert not world.frames(4).group(FIRST)
    assert world.frames(1).group(FIRST)


@pytest.mark.parametrize("spread_x,spread_y", [(0, 15), (127, 0), (63, 7), (1, 3)])
def test_spread(world, spread_x, spread_y):
    """A random number for each direction that has one."""
    world.table(0, (1, SECOND, world.type(0), dots(-8) + 1, dots(2) + 2, spread_x, spread_y))
    numbers, expected = Numbers(SEED), []
    for _ in GROUPS[SECOND]:
        x = dots(numbers() & spread_x) if spread_x else 0
        expected.append((dots(-8) + 1 + x, dots(2) + 2 + (dots(numbers() & spread_y) if spread_y else 0)))
    world.frames(len(expected))
    assert [(thing.x, thing.y) for thing in world.group(SECOND)] == expected


def test_without_room(world):
    """Left out, not made up for later."""
    world.table(0, (2, THIRD, world.type(0), 0, 0, 0, 0))
    world.frames(8)
    assert len(world.group(THIRD)) == 2
    world.clear()
    assert not world.frames(1).group(THIRD)
    assert len(world.frames(1).group(THIRD)) == 1
