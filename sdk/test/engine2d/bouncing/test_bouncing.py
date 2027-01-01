"""engine2d/bouncing: balls off the edges of an area and off each other. One call is one frame."""

import math
import random
import struct
from dataclasses import replace

import pytest

from objects import COUNT, GROUPS, SAFE, SELF_MOVING, Thing, World

SECOND = 1
A, B, C = GROUPS[SECOND][:3]
PART = 1 / 256
TABLE = (1, 1, 149, 30)                     # first and last dot
SIZE = 5


class Table:
    """Balls of the second group on a table. Places and speeds in dots."""

    def __init__(self, agent):
        self.agent, self.world = agent, World(agent)
        self.set()

    def set(self, area=TABLE, size=SIZE, loss=0, steps=8, hit="hit"):
        self.area, self.size = area, size
        self.agent.poke(self.agent.address("bouncing"),
                        struct.pack("<6BH", *area, loss, steps, self.agent.address(hit) if hit else 0))
        self.safe = self.world.type(1, width=size, height=size, flags=SELF_MOVING | SAFE)
        self.ball = self.world.type(0, width=size, height=size, flags=SELF_MOVING, info=self.safe)
        # least and highest place: up to the last part of the last dot
        self.low = area[:2]
        self.high = tuple(area[n + 2] + 2 - size - PART for n in (0, 1))
        return self

    def put(self, index, x, y, dx=0, dy=0, kind=None):
        word = lambda value: (round(value * 256) + 0x8000) % 0x10000 - 0x8000
        self.world.put(index, Thing(self.ball if kind is None else kind, word(dx), word(dy), 7, word(x), word(y), 1, 2, 3))

    def get(self, index):
        thing = self.world.get(index)
        return thing.x % 0x10000 / 256, thing.y % 0x10000 / 256, thing.dx / 256, thing.dy / 256

    def frame(self, count=1):
        for _ in range(count):
            self.agent.call("sdkMoveBouncing", "B", SECOND)
        return self

    @property
    def hits(self):
        count = self.agent.peek(self.agent.address("hitCount"))[0]
        data = self.agent.peek(self.agent.address("hits"), 2 * count) if count else b""
        return [(one, other or None) for one, other in zip(data[::2], data[1::2])]


@pytest.fixture
def table(agent):
    return Table(agent)


# ── the way ────────────────────────────────────────────────────────────

@pytest.mark.parametrize("dx,dy", [(0, 0), (3, 1), (-7.5, 2.25), (PART, -PART), (-0.3, -4)])
def test_way(table, dx, dy):
    """Exactly the speed. Nothing but the place changes, and no object beside the group."""
    for index in range(COUNT):
        table.put(index, 70, 15, 1, 1, kind=table.ball if index not in GROUPS[SECOND] else 0)
    table.put(A, 70, 15, dx, dy)
    before = table.world.all()
    table.frame()
    after = table.world.all()
    assert table.get(A) == (70 + before[A].dx / 256, 15 + before[A].dy / 256, before[A].dx / 256, before[A].dy / 256)
    after[A].x, after[A].y = before[A].x, before[A].y
    assert after == before and table.hits == []


# ── edges ──────────────────────────────────────────────────────────────

AREAS = [(TABLE, 5), ((0, 0, 155, 31), 1), ((20, 10, 243, 233), 11), ((40, 4, 70, 34), 8)]
SIDES = {"left": (0, -1), "right": (0, 1), "top": (1, -1), "bottom": (1, 1)}


@pytest.mark.parametrize("area,size", AREAS)
@pytest.mark.parametrize("side", SIDES)
def test_it_stands_at_the_edge_and_turns(table, area, size, side):
    """For one frame, at any speed. Without loss it goes back as fast."""
    table.set(area, size)
    axis, sign = SIDES[side]
    edge = table.high[axis] if sign > 0 else table.low[axis]
    middle = [(table.low[n] + table.high[n]) // 2 for n in (0, 1)]
    for speed in (PART, 0.5, 1, 3.7, 8, 15):
        for part in (0, 0.5, 1):            # of the way of the frame to the edge, the rest is beyond it
            place, way = list(middle), [0, 0]
            place[axis] = edge - sign * max(0, int(speed * part * 256) - 1) / 256
            way[axis] = sign * speed
            table.put(A, *place, *way)
            table.frame()
            x_y, d = table.get(A)[:2], table.get(A)[2:]
            assert table.hits == [(A, None)] and x_y[axis] == edge and x_y[1 - axis] == middle[1 - axis], (speed, part)
            assert d[axis] == pytest.approx(-sign * speed, abs=PART) and d[1 - axis] == 0
            table.frame()
            assert table.get(A)[axis] == pytest.approx(edge - sign * speed, abs=PART) and table.hits == []


@pytest.mark.parametrize("loss,left", [(0, 1), (1, 1 / 2), (3, 7 / 8)])
@pytest.mark.parametrize("dx,dy", [(4, 1), (-4, 1), (1, 4), (1, -4)])
def test_loss(table, loss, left, dx, dy):
    """Only of the speed towards the edge."""
    table.set(loss=loss)
    x = {4: 144, -4: 2}.get(dx, 70)
    y = {4: 25, -4: 2}.get(dy, 15)
    table.put(A, x, y, dx, dy)
    table.frame()
    assert table.get(A)[2:] == (-dx * left if abs(dx) == 4 else dx, -dy * left if abs(dy) == 4 else dy)


def test_corner(table):
    """Both directions turn, one hit."""
    for dx, dy in ((6, 6), (-6, 6), (6, -6), (-6, -6)):
        x, y = (table.high[n] - 2 if d > 0 else table.low[n] + 2 for n, d in enumerate((dx, dy)))
        table.put(A, x, y, dx, dy)
        table.frame()
        assert table.get(A) == (table.high[0] if dx > 0 else 1, table.high[1] if dy > 0 else 1, -dx, -dy)
        assert table.hits == [(A, None)]


@pytest.mark.parametrize("dx,dy", [(8, 3), (-8, 3), (4, -8), (-4, 8), (15, -5)])
def test_it_stands_where_its_way_meets_the_edge(table, dx, dy):
    rng = random.Random(dx * dy)
    for _ in range(12):
        way = rng.uniform(0.05, 0.95)       # of a frame to the edge
        if abs(dx) > abs(dy):
            x = (table.high[0] if dx > 0 else 1) - way * dx
            y = 15 - way * dy
        else:
            x = 70 - way * dx
            y = (table.high[1] if dy > 0 else 1) - way * dy
        table.put(A, x, y, dx, dy)
        table.frame()
        assert table.get(A)[:2] == pytest.approx((x + way * dx, y + way * dy), abs=1)


def test_it_stands_at_the_edge_with_steps_too(table):
    """Another one is near, so the frame has steps. The rest of them does not move it."""
    table.put(A, 4, 15, -8, 0)
    table.put(B, 10, 25)
    table.frame()
    assert table.get(A) == (1, 15, 8, 0) and table.hits == [(A, None)]


def test_hit_at_the_edge(table):
    """It stands there and has turned, then another one hits it from above: it does not turn once more."""
    table.set(loss=1)
    table.put(A, 4, 15, -4, 0)
    table.put(B, 1, 6.3, 0, 4)
    table.frame()
    assert table.hits == [(A, None), (A, B)]
    assert table.get(A) == (1, 15, 2, 4) and table.get(B)[2:] == (0, 0)


@pytest.mark.parametrize("axis", [0, 1])
@pytest.mark.parametrize("high", [False, True])
def test_outside_on_the_way_back(table, axis, high):
    """It goes to the edge, but it does not turn again."""
    place, speed = [70, 15], [0, 0]
    place[axis] = table.high[axis] + 4 if high else table.low[axis] - 4
    speed[axis] = -1 if high else 1
    table.put(A, *place, *speed)
    table.frame()
    place[axis] = (table.high if high else table.low)[axis]
    assert table.get(A) == (*place, *speed) and table.hits == []


def test_along_the_edge_is_no_hit(table):
    table.put(A, 50, 1, 2, 0)
    table.put(B, 50, table.high[1], 2, 0)
    table.frame(3)
    assert table.get(A) == (56, 1, 2, 0) and table.get(B) == (56, table.high[1], 2, 0) and table.hits == []


# ── off each other ─────────────────────────────────────────────────────

def test_head_on(table):
    """Equal weights exchange their speeds."""
    for one, two in ((2, 0), (0, -2), (3, -1), (1, -3), (3, 1)):
        table.put(A, 60, 15, one, 0)
        table.put(B, 66, 15, two, 0)
        for _ in range(10):
            table.frame()
            if table.hits:
                break
        assert table.hits == [(A, B)] and (table.get(A)[2:], table.get(B)[2:]) == ((two, 0), (one, 0))


@pytest.mark.parametrize("size", [1, 5, 11])
def test_all_directions_against_ideal_discs(table, size):
    """They touch at the angle, one comes from there. All signs of place and speed occur."""
    table.set((1, 1, 200, 200), size)
    for angle in range(0, 360, 15):
        cos, sin = math.cos(math.radians(angle)), math.sin(math.radians(angle))
        for turn in (-40, 0, 40):           # of the way against the line between the centres
            speed = 1.5
            dx, dy = (speed * f(math.radians(angle + turn)) for f in (math.cos, math.sin))
            gap = size + 0.1
            table.put(A, 100, 100, dx, dy)
            table.put(B, 100 + gap * cos, 100 + gap * sin)
            start = table.get(A)
            for _ in range(3):
                table.frame()
                if table.hits:
                    break
            one, two = table.get(A)[2:], table.get(B)[2:]
            if size > 1:                    # places are exact to 1/16 dot, too coarse for a direction of 1 dot
                along = start[2] * cos + start[3] * sin
                assert two == pytest.approx((along * cos, along * sin), abs=0.45), (angle, turn)
                assert table.hits == [(A, B)]
            assert one[0] + two[0] == start[2] and one[1] + two[1] == start[3]      # nothing is lost
            assert sum(v * v for v in one + two) == pytest.approx(speed * speed, abs=0.06)


@pytest.mark.parametrize("dx,dy", [(8, 0), (-8, 0), (0, 8), (0, -8), (5.6, 5.6), (-15, 0)])
def test_fast_objects_do_not_jump(table, dx, dy):
    """With steps. In one step it is past the other before anything is noticed."""
    area = (1, 1, 200, 200)
    for steps, bounces in ((8, True), (4, True), (1, False), (0, False)):
        table.set(area, steps=steps)
        table.put(A, 100 - dx / 2, 100 - dy / 2, dx, dy)
        table.put(B, 100, 100)
        if abs(dx + dy) < 11:               # it must be beyond the other after one frame
            table.set(area, 3, steps=steps)
        table.frame()
        assert bool(table.hits) == bounces, steps


def test_two_at_rest_side_by_side_need_no_steps(table):
    """Steps are for objects that can meet. They round the way, so the exact way shows that there are none."""
    table.put(A, 20, 15)
    table.put(B, 26, 15)
    table.put(C, 100, 15, 3 + 5 * PART, 1 + 3 * PART)
    table.frame()
    assert table.get(C)[:2] == (103 + 5 * PART, 16 + 3 * PART)


@pytest.mark.parametrize("size", [3, 5, 11])
@pytest.mark.parametrize("steps", [1, 2])
def test_head_on_as_fast_as_possible(table, size, steps):
    """Steps wider than the balls: some jump over each other, those that hit exchange their speeds."""
    table.set((1, 1, 200, 200), size=size, steps=steps)
    hits = 0
    for distance in range(size + 1, size + 30):
        for along in (0, 1):
            turn = lambda x, y: (y, x) if along else (x, y)
            table.put(A, *turn(80, 100), *turn(14, 0))
            table.put(B, *turn(80 + distance, 100), *turn(-15, 0))
            table.frame()
            if table.hits:
                hits += 1
                assert table.get(A)[2:] == pytest.approx(turn(-15, 0), abs=0.2)
                assert table.get(B)[2:] == pytest.approx(turn(14, 0), abs=0.2)
    assert hits >= 4


@pytest.mark.parametrize("steps", [8, 4])
def test_direction_after_a_hit(table, steps):
    """Along the line between the centres where the balls touch, neither too thin nor too thick."""
    table.set((1, 1, 200, 200), steps=steps)
    rng, errors = random.Random(1), []
    for _ in range(60):
        offset = rng.uniform(-4.5, 4.5)
        table.put(A, 80 + rng.uniform(0, 8), 100, 8, 0)
        table.put(B, 100, 100 + offset)
        for _ in range(5):
            table.frame()
            if table.hits:
                break
        dx, dy = table.get(B)[2:]
        error = math.degrees(math.atan2(dy, dx) - math.asin(offset / SIZE))
        errors.append(error if offset > 0 else -error)      # + = too thin
    mean, most = sum(errors) / len(errors), max(map(abs, errors))
    print(f"RES {steps} steps: mean {mean:.2f}, up to {most:.1f} degrees")
    assert abs(mean) < 0.5 and most < 4


def test_no_contact(table):
    """Beside each other, parting, at rest, or at opposite edges of a large area."""
    for one, two in (((60, 10, 1, 0), (62, 15.1, 0, 0)), ((60, 10, -1, 0), (64, 10, 1, 0)), ((60, 10), (62, 10)),
                     ((60, 10, 1, 1), (60, 10, 1, 1))):
        table.put(A, *one)
        table.put(B, *two)
        table.frame()
        assert table.hits == []
    table.set((0, 0, 223, 223), 11)
    table.put(A, 0, 100, 15, 0)
    table.put(B, 212, 100, -15, 0)
    table.frame()
    assert table.hits == [] and table.get(A)[2:] == (15, 0) and table.get(B)[2:] == (-15, 0)


def test_safe_objects_bounce_off_the_edges_only(table):
    for kinds in ((table.safe, None), (None, table.safe)):
        table.put(A, 60, 15, 2, 0, kinds[0])
        table.put(B, 63, 15, 0, 0, kinds[1])
        table.frame()
        assert table.hits == [] and table.get(A)[:2] == (62, 15)
    table.put(A, 2, 15, -2, 0, table.safe)
    table.frame()
    assert table.hits == [(A, None)] and table.get(A) == (1, 15, 2, 0)


def test_free_objects_are_not_there(table):
    table.put(A, 60, 15, 2, 0)
    table.put(B, 63, 15, -2, 0, kind=0)
    before = table.world.get(B)
    table.frame()
    assert table.hits == [] and table.world.get(B) == before and table.get(A)[:2] == (62, 15)


# ── what a hit means ───────────────────────────────────────────────────

def test_one_that_stands_at_the_edge_is_hit(table):
    """It has not moved since it reached the edge, so it is not set back either."""
    places = []
    for speed in (7, -7):                   # B hits it, B goes away: the same steps
        table.put(A, 70, table.high[1] - 1, 4, 6)
        table.put(B, 70, table.high[1] - 9, 0, speed)
        table.frame()
        assert (A, None) in table.hits and ((A, B) in table.hits) == (speed > 0)
        places.append(table.get(A)[:2])
    assert places[0] == places[1]


def test_a_hit_goes_on_in_the_same_frame(table):
    """A row of three: the last one takes the speed."""
    for index, x, dx in ((A, 60, 4), (B, 66, 0), (C, 71.5, 0)):
        table.put(index, x, 15, dx, 0)
    table.frame()
    assert table.hits == [(A, B), (B, C)]
    assert [table.get(index)[2] for index in (A, B, C)] == [0, 0, 4]


@pytest.mark.parametrize("name,left", [("hit", [A, B, C]), ("hitRemove1", [B, C]), ("hitRemove2", [A])])
def test_a_hit_may_remove(table, name, left):
    """The removed one meets nobody any more, the other one goes on."""
    table.set(hit=name)
    table.put(A, 60, 15, 4, 0)
    table.put(B, 66, 13)
    table.put(C, 66, 17)
    table.frame()
    assert [index for index in (A, B, C) if table.world.get(index).type] == left
    assert table.hits == ([(A, B)] if name == "hitRemove1" else [(A, B), (A, C)])


def test_a_hit_may_make_it_safe(table):
    """It lies over a third one that comes towards it, and does not meet it any more."""
    for name, more in (("hit", [(A, C)]), ("hitSafe", [])):
        table.set(hit=name, steps=1)
        table.put(A, 60, 15, 1, 0)
        table.put(B, 65, 15)
        table.put(C, 61, 18, 0, -1)
        table.frame()
        assert table.hits == [(A, B)] + more, name


def test_the_edge_may_remove(table):
    table.set(hit="hitRemove1")
    table.put(A, 2, 15, -3, 0)
    table.frame(3)
    assert not table.world.get(A).type


def test_without_a_hit_function(table):
    table.set(hit=None)
    table.put(A, 60, 15, 2, 0)
    table.put(B, 66, 15)
    table.put(C, 2, 15, -3, 0)
    table.frame(3)
    assert table.get(A)[2] == 0 and table.get(B)[2] == 2 and table.get(C)[2] == 3


# ── all together ───────────────────────────────────────────────────────

@pytest.mark.parametrize("seed", range(6))
@pytest.mark.parametrize("steps", [4, 8])
def test_long(table, steps, seed):
    """Seven balls without loss: nobody leaves the table, no energy from nothing, hardly any is lost."""
    rng = random.Random(seed)
    table.set(steps=steps)
    for n, index in enumerate(GROUPS[SECOND]):
        table.put(index, 5 + 20 * n, rng.uniform(2, 24), rng.uniform(-4, 4), rng.uniform(-4, 4))
    energy = lambda: sum(dx * dx + dy * dy for _, _, dx, dy in map(table.get, GROUPS[SECOND]))
    start, pairs, edges = energy(), 0, 0
    for _ in range(120):
        table.frame()
        for index in GROUPS[SECOND]:
            x, y, *_ = table.get(index)
            assert 1 <= x <= table.high[0] and 1 <= y <= table.high[1]
        pairs += sum(other is not None for _, other in table.hits)
        edges += sum(other is None for _, other in table.hits)
    assert pairs > 10 and edges > 30
    assert energy() == pytest.approx(start, rel=0.05)
