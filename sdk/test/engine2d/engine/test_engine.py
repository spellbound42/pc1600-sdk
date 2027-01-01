"""engine2d/engine: objects in their groups, the order of a frame, way, life, field, contacts and drawing."""

import math
import random
import struct
from dataclasses import replace

import pytest

from objects import COUNT, GROUPS, HEADING_X, HEADING_Y, NO_GROUP, NO_IMAGE, SAFE, SELF_MOVING, Thing, World, dots

FIRST, SECOND, THIRD = range(3)
A, B, C = (group[0] for group in GROUPS)    # the first object of each group
LINE, LINES = 156, 4                        # LCD_LINE_SIZE, LCD_LINES
FIELD = (LINE, 8 * LINES)
TICK = 1 / 64


@pytest.fixture
def world(agent):
    agent.call("start")
    yield World(agent)
    agent.machine.send("pause")             # a call that does not return leaves the machine running


def run(world, frames=1, ticks=0):
    """The calls of the engine: 'd' gameDraw, 'u' gameUpdate, (what, object) or ('t', object1, object2)."""
    world.agent.call("sdkRunEngine2D", "BB", ticks, frames)
    return calls(world)


def calls(world):
    agent, result = world.agent, []
    count = agent.peek(agent.address("called"))[0]
    assert count < 120                      # CALLS of the stub
    data = agent.peek(agent.address("calls"), 3 * count) if count else b""
    for what, *indices in struct.iter_unpack("3B", data):
        indices = [index for index in indices if index]
        result.append((chr(what), *indices) if indices else chr(what))
    return result


def events(world, what, frames=1):
    return [call[1:] for call in run(world, frames) if call[0] == what]


def contacts(world, *entries):
    agent = world.agent
    data = b"".join(struct.pack("<BBH", one, two, agent.address(name)) for one, two, name in entries)
    agent.poke(agent.address("gameContacts"), data + bytes([NO_GROUP]))


# ── objects in their groups ────────────────────────────────────────────

def test_reset(world):
    """All groups are empty, the objects between them stay. The field is the screen."""
    for index in range(COUNT):
        world.put(index, Thing(*[0x7F] * 9))
    world.field(1, 2, 3, 4)
    world.agent.call("sdkResetEngine2D")
    for index, thing in enumerate(world.all()):
        used = any(index in group for group in GROUPS)
        assert thing == (Thing() if used else Thing(*[0x7F] * 9)), index
    assert world.agent.peek(world.agent.address("sdkFieldWidth"), 4) == bytes([*FIELD, 0, 0])


def test_add(world):
    address = world.type(1, dx=-300, dy=5, life=7, every=9)
    world.put(B, Thing(data=1, image=2, until_act=3))   # left over
    assert world.add(SECOND, 1, -3, 0x1234) == B
    assert world.get(B) == Thing(address, -300, 5, 7, -3, 0x1234, 0, 9, 0)
    assert all(not thing.type for index, thing in enumerate(world.all()) if index != B)


@pytest.mark.parametrize("group", [FIRST, SECOND, THIRD])
def test_add_until_the_group_is_full(world, group):
    world.type(0)
    world.put(GROUPS[group][-1] + 1, Thing(0))          # free, but not of the group
    assert [world.add(group, 0, n, 0) for n in range(len(GROUPS[group]))] == list(GROUPS[group])
    before = world.all()
    assert world.add(group, 0, 99, 0) is None
    assert world.all() == before


def test_add_takes_the_first_free_place(world):
    address = world.type(0)
    for index in (B, B + 1, B + 3):
        world.put(index, Thing(address))
    assert [world.add(SECOND, 0, 0, 0) for _ in range(2)] == [B + 2, B + 4]


def test_change_type(world):
    world.type(1, dx=1, dy=2, life=3, every=4)
    address = world.type(2, dx=5, dy=6, life=70, every=80)
    world.add(FIRST, 1, 100, 200)
    world.put(A, replace(world.get(A), dx=-9, dy=-8, image=5, data=6))
    world.agent.call("sdkChangeObjectType", "BB", A, 2)
    assert world.get(A) == Thing(address, -9, -8, 70, 100, 200, 5, 80, 6)


@pytest.mark.parametrize("group", [FIRST, SECOND, THIRD])
def test_is_group_empty(world, group):
    empty = lambda: world.agent.call("sdkIsGroupEmpty", "B", group).ret_bool
    address = world.type(0)
    for index in range(COUNT):
        world.put(index, Thing(0 if index in GROUPS[group] else address))
    assert empty()
    for index in GROUPS[group]:
        world.put(index, Thing(address))
        assert not empty()
        world.put(index, Thing())


@pytest.mark.parametrize("speed", [0, 1, 2, 127, 128, 255])
def test_speed_in_all_headings(world, speed):
    for heading in range(16):
        world.agent.call("sdkSetObjectSpeed", "BBB", A, heading, speed)
        assert world.get(A) == Thing(0, HEADING_X[heading] * speed, HEADING_Y[heading] * speed)


def test_headings_are_a_circle(world):
    read = lambda name: struct.unpack("16b", world.agent.peek(world.agent.address(name), 16))
    for name, function in (("sdkHeadingX", math.cos), ("sdkHeadingY", math.sin)):
        assert read(name) == pytest.approx([127 * function(n * math.pi / 8) for n in range(16)], abs=1)


# ── a frame ────────────────────────────────────────────────────────────

def test_order_of_a_frame(world):
    """The acts see the place that was drawn, the contacts that after the move."""
    world.type(0, act="act")
    world.type(1, dx=dots(1), life=2, end="end")
    contacts(world, (FIRST, SECOND, "touch"))
    world.add(FIRST, 0, dots(50), 0)
    world.add(SECOND, 1, dots(48), 0)
    assert run(world, 3) == ["d", ("a", A), "u",
                             "d", ("a", A), "u", ("e", B), ("t", A, B),
                             "d", ("a", A), "u",
                             "d", ("a", A), "u"]


def test_update_ends_the_run(world):
    """At once, nothing moves any more."""
    world.type(0, dx=dots(1), life=1)
    world.add(FIRST, 0, 0, 0)
    assert run(world, 0) == ["d", "u"]
    assert world.get(A).dot == (0, 0)


def test_break_ends_the_run(world):
    world.agent.start_call("sdkRunEngine2D", "BB", 6, 100)
    world.agent.machine.send("wait 0.25s")
    world.agent.machine.send("key-down break")
    world.agent.finish_call(1)
    log = calls(world)
    assert log == ["d", "u"] * (len(log) // 2) + ["d"] and 3 <= len(log) <= 9


@pytest.mark.parametrize("ticks", [1, 6])
def test_pace(world, ticks):
    run(world, 9, ticks)
    assert world.agent.seconds == pytest.approx(10 * ticks * TICK, abs=TICK + 0.005)


def test_buttons_of_the_frame(world):
    """Those of the frame before the update, no older ones."""
    agent = world.agent
    agent.start_call("sdkRunEngine2D", "BB", 6, 7)      # 8 updates, 0.094 s each
    agent.machine.send("wait 0.21s")
    agent.machine.send("key-down 4")
    agent.machine.send("wait 0.03s")
    agent.machine.send("key-up 4")
    agent.finish_call()
    assert agent.peek(agent.address("held"))[0] == 0b00100000


# ── acts ───────────────────────────────────────────────────────────────

@pytest.mark.parametrize("every", [1, 2, 5])
def test_act_every_so_many_frames(world, every):
    world.type(0, act="act", every=every)
    world.add(THIRD, 0, 0, 0)
    log = run(world, 12)
    assert [log[:n].count("u") + 1 for n, call in enumerate(log) if call == ("a", C)] == list(range(every, 14, every))


def test_acts_in_the_order_of_the_groups(world):
    world.type(0, act="act")
    world.type(1)
    for group, index in ((THIRD, 0), (SECOND, 0), (SECOND, 1), (SECOND, 0), (FIRST, 0)):
        world.add(group, index, 0, 0)
    assert events(world, "a", 0) == [(A,), (B,), (B + 2,), (C,)]


def test_act_may_remove(world):
    world.type(0, act="actRemove", dx=dots(1))
    world.add(FIRST, 0, 0, 0)
    assert events(world, "a", 3) == [(A,)]
    assert world.get(A).type == 0


# ── way and life ───────────────────────────────────────────────────────

@pytest.mark.parametrize("dx,dy", [(0, 0), (100, 0), (-100, 300), (256, -1), (-300, -257)])
def test_way(world, dx, dy):
    world.type(0, dx=dx, dy=dy, edge="edge")
    world.add(SECOND, 0, dots(60), dots(16))
    run(world, 10)
    assert (world.get(B).x, world.get(B).y) == (dots(60) + 10 * dx, dots(16) + 10 * dy)


def test_self_moving(world):
    """It stays where the game puts it and keeps its speed. The next one moves as usual."""
    world.type(0, dx=300, dy=-200, flags=SELF_MOVING)
    world.type(1, dx=300)
    world.add(SECOND, 0, dots(60), dots(16))
    world.add(SECOND, 1, dots(60), dots(16))
    run(world, 5)
    still, moved = world.get(B), world.get(B + 1)
    assert (still.x, still.y, still.dx, still.dy) == (dots(60), dots(16), 300, -200)
    assert moved.x == dots(60) + 5 * 300


def test_self_moving_has_life_edge_and_contacts(world):
    """At the last dot of the field it is in, beyond it the edge is told."""
    world.type(0, dx=dots(1), life=3, end="end", edge="edge", flags=SELF_MOVING)
    world.type(1)
    contacts(world, (FIRST, SECOND, "touch"))
    world.add(FIRST, 0, dots(FIELD[0] - 1), 0)
    world.add(SECOND, 1, dots(FIELD[0] - 1), 0)
    assert [call for call in run(world, 3) if call[0] in "eot"] == [("t", A, B)] * 2 + [("e", A), ("t", A, B)]
    world.put(A, replace(world.get(A), x=dots(FIELD[0])))
    assert events(world, "o", 2) == [(A,)] * 2


def test_end_changes_to_self_moving(world):
    """The new type counts in the same frame."""
    other = world.type(1, flags=SELF_MOVING)
    world.type(0, life=2, end="endChange", info=other, dx=dots(1))
    world.add(FIRST, 0, 0, 0)
    run(world, 4)
    assert world.get(A).dot == (1, 0)


@pytest.mark.parametrize("life", [1, 2, 30])
def test_life(world, life):
    world.type(0, life=life)
    world.add(FIRST, 0, 0, 0)
    run(world, life - 1)
    assert world.get(A).type
    run(world, 1)
    assert not world.get(A).type


def test_no_end_of_life(world):
    world.type(0)
    world.add(FIRST, 0, 0, 0)
    run(world, 50)
    assert world.get(A).type and world.get(A).life == 0


@pytest.mark.parametrize("name,there", [("end", True), ("endRemove", False)])
def test_end_of_life_is_told_once(world, name, there):
    world.type(0, life=3, end=name, dx=dots(1))
    world.add(FIRST, 0, 0, 0)
    assert events(world, "e", 6) == [(A,)]
    assert bool(world.get(A).type) == there
    assert world.get(A).dot == (6 if there else 2, 0)


def test_end_changes_the_type(world):
    """The object goes on in the same frame."""
    other = world.type(1, life=9, every=5, act="act")
    world.type(0, life=2, end="endChange", info=other, dx=dots(1))
    world.add(FIRST, 0, 0, 0)
    run(world, 2)
    thing = world.get(A)
    assert (thing.type, thing.life, thing.dot) == (other, 9, (2, 0))


# ── the edge of the field ──────────────────────────────────────────────

SIDES = [(-1, 0), (1, 0), (0, -1), (0, 1)]


@pytest.mark.parametrize("field", [FIELD, (100, 20), (200, 200)])
@pytest.mark.parametrize("width,height", [(1, 1), (14, 12)])
@pytest.mark.parametrize("dx,dy", SIDES)
def test_edge(world, field, width, height, dx, dy):
    """Told when the last dot has left the field, not before."""
    last = {-1: 1 - width, 1: field[0] - 1}.get(dx, 10), {-1: 1 - height, 1: field[1] - 1}.get(dy, 10)
    world.type(0, width=width, height=height, dx=dots(dx), dy=dots(dy), edge="edge")
    world.type(1, width=width, height=height, dx=dots(dx), dy=dots(dy))
    world.field(*field)
    world.add(FIRST, 0, dots(last[0] - dx), dots(last[1] - dy))
    world.add(SECOND, 1, dots(last[0] - dx), dots(last[1] - dy))
    assert events(world, "o") == [] and world.get(B).type
    assert events(world, "o") == [(A,)]
    assert world.get(A).type and not world.get(B).type


# ── contacts ───────────────────────────────────────────────────────────

def overlap(one, two):
    """one, two: (x, y, width, height)"""
    return all(one[n] < two[n] + two[n + 2] and two[n] < one[n] + one[n + 2] for n in (0, 1))


def place(world, index, box):
    """An object at rest with a type of its own."""
    x, y, width, height = box
    world.put(index, Thing(world.type(index - 5, width=width, height=height, edge="edge"), x=dots(x), y=dots(y)))


@pytest.mark.parametrize("seed", range(6))
def test_contacts_of_random_boxes(world, seed):
    """Also beyond the edges of the field, up to the last dot. The types are 0 and those of SECOND."""
    rng, widest, highest = random.Random(seed), 24, 24
    field = rng.choice([FIELD, (208, 208)])
    world.field(*field)
    contacts(world, (FIRST, SECOND, "touch"))

    def box(near=None):
        width, height = rng.randint(1, widest), rng.randint(1, highest)
        if near and rng.random() < 0.8:
            x, y = near[0] + rng.randint(-width - 1, near[2] + 1), near[1] + rng.randint(-height - 1, near[3] + 1)
        else:
            x, y = rng.randint(1 - width, field[0] - 1), rng.randint(1 - height, field[1] - 1)
        return max(1 - width, min(field[0] - 1, x)), max(1 - height, min(field[1] - 1, y)), width, height

    seen = 0
    for _ in range(25):
        one = box()
        world.put(A, Thing(world.type(0, width=one[2], height=one[3], edge="edge"), x=dots(one[0]), y=dots(one[1])))
        others = {index: box(one) for index in list(GROUPS[SECOND])[:7]}
        for index, other in others.items():
            place(world, index, other)
        expected = [(A, index) for index, other in others.items() if overlap(one, other)]
        assert events(world, "t") == expected, (one, others)
        seen += len(expected)
    assert 40 < seen < 150


@pytest.mark.parametrize("size,field", [(16, 224), (24, 208)])
def test_opposite_edges_do_not_touch(world, size, field):
    """The largest field for objects of this size."""
    world.field(field, field)
    world.type(0, width=size, height=size, edge="edge")
    contacts(world, (FIRST, SECOND, "touch"))
    world.add(FIRST, 0, dots(1 - size), 0)
    world.add(SECOND, 0, dots(field - 1), 0)
    world.add(FIRST, 0, dots(100), dots(1 - size))
    world.add(SECOND, 0, dots(100), dots(field - 1))
    assert events(world, "t") == []


@pytest.fixture
def heap(world):
    """Two of FIRST, three of SECOND, two of THIRD, all at one place. types[1] is safe."""
    safe = world.type(1, width=5, height=5, flags=SAFE)
    world.type(0, width=5, height=5, info=safe)
    for group, count in ((FIRST, 2), (SECOND, 3), (THIRD, 2)):
        for _ in range(count):
            world.add(group, 0, dots(50), dots(10))
    return world


def test_every_pair_in_the_order_of_the_table(heap):
    contacts(heap, (THIRD, FIRST, "touch"), (FIRST, SECOND, "touch"))
    assert events(heap, "t") == [(c, a) for c in (C, C + 1) for a in (A, A + 1)] \
        + [(a, b) for a in (A, A + 1) for b in (B, B + 1, B + 2)]


def test_no_contacts(heap):
    contacts(heap)
    assert events(heap, "t") == []


@pytest.mark.parametrize("index", [A, B + 1])
def test_safe_objects_touch_nothing(heap, index):
    heap.put(index, replace(heap.get(index), type=heap.type(1, width=5, height=5, flags=SAFE)))
    contacts(heap, (FIRST, SECOND, "touch"))
    assert events(heap, "t") == [(a, b) for a in (A, A + 1) for b in (B, B + 1, B + 2) if index not in (a, b)]


@pytest.mark.parametrize("name,expected", [
    ("touchRemove1", [(A, B), (A + 1, B)]),                     # nothing more for the removed one
    ("touchSafe", [(A, B), (A + 1, B)]),
    ("touchRemove2", [(A, B), (A, B + 1), (A, B + 2)])])        # nothing left for the next one
def test_contact_changes_the_objects(heap, name, expected):
    contacts(heap, (FIRST, SECOND, name))
    assert events(heap, "t") == expected
    assert events(heap, "t") == []


def test_removed_object_touches_nothing_in_the_next_contact(heap):
    contacts(heap, (FIRST, SECOND, "touchRemove1"), (THIRD, FIRST, "touch"), (THIRD, SECOND, "touch"))
    assert events(heap, "t") == [(A, B), (A + 1, B)] + [(c, b) for c in (C, C + 1) for b in (B, B + 1, B + 2)]


# ── drawing ────────────────────────────────────────────────────────────

PICTURE = random.Random(1600).randbytes(256)
BACKGROUND = random.Random(1500).randbytes(LINE)


def draw(world, things, camera=(0, 0)):
    """things: (x, y, width, strips, image). Compares with a picture made dot by dot, over a background."""
    agent = world.agent
    base = agent.buf_address
    agent.set_buf(PICTURE)
    area = bytearray(BACKGROUND * (LINES + 2))
    agent.poke(agent.address("screen"), bytes(area))
    for index, (x, y, width, strips, image) in zip([A, A + 1, *GROUPS[SECOND][:6]], things):
        number = index - A if index < B else index - B + 2
        world.put(index, Thing(world.type(number, dots=base, width=width, height=8 * strips, strips=strips),
                               x=dots(x) + 0xFF, y=dots(y) + 0xFF, image=image))
        if image == NO_IMAGE:
            continue
        for column in range(width):
            for row in range(8 * strips):
                left, top = x - camera[0] + column, y - camera[1] + row
                source = PICTURE[(image * strips + row // 8) * width + column]
                if source >> row % 8 & 1 and 0 <= left < LINE and 0 <= top < 8 * LINES:
                    area[LINE + top // 8 * LINE + left] |= 1 << top % 8
    agent.call("sdkDrawObjects")
    assert agent.peek(agent.address("screen"), len(area)) == bytes(area), (things, camera)


@pytest.mark.parametrize("image", [0, 1, 3, NO_IMAGE])
@pytest.mark.parametrize("width,strips", [(5, 1), (14, 2), (8, 4)])
def test_draw_a_picture(world, width, strips, image):
    draw(world, [(70, 3, width, strips, image)])


def test_draw_nothing(world):
    draw(world, [])


@pytest.mark.parametrize("seed", range(4))
@pytest.mark.parametrize("field", [FIELD, (242, 224)])
def test_draw_many_with_the_camera(world, field, seed):
    """Everywhere in the field and just beyond its edges, the camera at any place in it."""
    rng = random.Random(seed)
    for _ in range(12):
        camera = rng.randint(0, field[0] - LINE), rng.randint(0, field[1] - 8 * LINES)
        world.field(*field, *camera)
        things = []
        for _ in range(8):
            width, strips = rng.randint(1, 14), rng.randint(1, 4)
            things.append((rng.randint(1 - width, field[0] - 1), rng.randint(1 - 8 * strips, field[1] - 1), width,
                           strips, rng.randint(0, 3)))
        draw(world, things, camera)
