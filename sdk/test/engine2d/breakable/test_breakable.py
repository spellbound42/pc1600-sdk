"""engine2d/breakable: points, sound and pieces of an object that breaks."""

import struct

import pytest

from objects import GROUPS, HEADING_X, HEADING_Y, Numbers, Thing, World

FIRST, SECOND, THIRD = range(3)
A, B, C = (group[0] for group in GROUPS)    # the first object of each group
SEED = 0x1600


class Breaking(World):
    def __init__(self, agent):
        super().__init__(agent)
        agent.call("sdkSetRandomSeed", "H", SEED)

    def info(self, index, points=0, sound=False, rank=0, becomes=0, pieces=0, group=0, scatter=0):
        """Sets breaks[index], result: its address."""
        address = self.agent.address("breaks") + 10 * index
        self.agent.poke(address, struct.pack("<HHBHBBB", points, self.agent.address("sound") if sound else 0, rank,
                                             becomes, pieces, group, scatter))
        return address

    def break_(self, *indices):
        self.agent.call("sdkBreakBoth" if len(indices) == 2 else "sdkBreakObject", "B" * len(indices), *indices)

    @property
    def score(self):
        return int.from_bytes(self.agent.peek(self.agent.address("sdkScore"), 2), "little")

    @property
    def rank(self):
        """Of the event sound that plays, None = none."""
        plays = any(self.agent.peek(self.agent.address("_sdkEventSound"), 2))
        return self.agent.peek(self.agent.address("_sdkEventRank"))[0] if plays else None


@pytest.fixture
def world(agent):
    return Breaking(agent)


def test_without_info_it_is_just_gone(world):
    world.type(0)
    for group in (FIRST, SECOND):
        world.add(group, 0, 5, 6)
    world.break_(A)
    assert not world.get(A).type and world.get(B).type
    assert (world.score, world.rank) == (0, None)


@pytest.mark.parametrize("points", [0, 1, 255, 256, 300, 65535])
def test_points_of_one_object(world, points):
    world.type(0, info=world.info(0, points=points))
    world.add(FIRST, 0, 0, 0)
    world.break_(A)
    assert world.score == points


def test_points_add_up(world):
    world.type(0, info=world.info(0, points=200))
    for total in (200, 400, 600):
        world.add(SECOND, 0, 0, 0)
        world.break_(B)
        assert world.score == total and not world.group(SECOND)


@pytest.mark.parametrize("playing,rank,expected", [(None, 2, 2), (1, 2, 2), (3, 2, 3)])
def test_sound_with_its_rank(world, playing, rank, expected):
    if playing is not None:
        world.agent.call("startSound", "B", playing)
    world.type(0, info=world.info(0, sound=True, rank=rank))
    world.add(FIRST, 0, 0, 0)
    world.break_(A)
    assert world.rank == expected


def test_without_sound(world):
    world.agent.call("startSound", "B", 0)
    world.type(0, info=world.info(0, points=1, rank=5))
    world.add(FIRST, 0, 0, 0)
    world.break_(A)
    assert world.rank == 0


def test_pieces_in_its_place(world):
    """The first one takes the place that the broken object has left. Way and life as their type says."""
    piece = world.type(1, dx=70, dy=-80, life=9, every=4)
    world.type(0, dx=5, info=world.info(0, becomes=piece, pieces=3, group=SECOND))
    world.add(SECOND, 0, 0x1234, -0x234)
    world.break_(B)
    assert [world.get(index) for index in GROUPS[SECOND]] \
        == [Thing(piece, 70, -80, 9, 0x1234, -0x234, 0, 4, 0)] * 3 + [Thing()] * 4


def test_pieces_in_another_group(world):
    piece = world.type(1)
    world.type(0, info=world.info(0, becomes=piece, pieces=1, group=THIRD))
    world.add(SECOND, 0, 7, 8)
    world.break_(B)
    assert not world.group(SECOND)
    assert [(thing.type, thing.x, thing.y) for thing in world.group(THIRD)] == [(piece, 7, 8)]


@pytest.mark.parametrize("scatter", [1, 3, 200])
def test_pieces_scatter(world, scatter):
    world.type(0, info=world.info(0, becomes=world.type(1, dx=999), pieces=4, group=FIRST, scatter=scatter))
    world.add(SECOND, 0, 0, 0)
    world.break_(B)
    numbers = Numbers(SEED)
    headings = [numbers() & 15 for _ in range(4)]
    assert [(thing.dx, thing.dy) for thing in world.group(FIRST)] \
        == [(HEADING_X[heading] * scatter, HEADING_Y[heading] * scatter) for heading in headings]


def test_more_pieces_than_room(world):
    piece = world.type(1)
    world.type(0, info=world.info(0, points=5, becomes=piece, pieces=6, group=THIRD, scatter=2))
    world.add(FIRST, 0, 0, 0)
    before = world.all()
    world.break_(A)
    assert len(world.group(THIRD)) == 2 and world.score == 5
    numbers = Numbers(SEED)
    numbers(), numbers()                    # one for each piece that there is
    assert world.agent.peek(world.agent.address("_sdkRandomSeed"), 2) == numbers.seed.to_bytes(2, "little")
    after = world.all()
    assert after[A + 1:C] == before[A + 1:C] and after[C + 2:] == before[C + 2:]


def test_both_break_the_second_first(world):
    """Seen from the pieces, both fall into one group."""
    pieces = [world.type(2), world.type(3)]
    for index, group in ((0, FIRST), (1, SECOND)):
        world.type(index, info=world.info(index, points=10 + index, becomes=pieces[index], pieces=1, group=THIRD))
        world.add(group, index, 0, 0)
    world.break_(A, B)
    assert world.score == 21 and not world.group(FIRST) and not world.group(SECOND)
    assert [thing.type for thing in world.group(THIRD)] == pieces[::-1]
