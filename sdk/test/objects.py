"""Objects and types of the engine2d stubs (engine2d/game.h), and random numbers as util/random gives them."""

import struct
from dataclasses import astuple, dataclass

GROUPS = [range(1, 5), range(6, 13), range(14, 16)]     # indices in objects
COUNT = 17
SAFE, SELF_MOVING, NO_IMAGE, NO_GROUP = 0x01, 0x02, 0xFF, 0xFF
HEADING_X = [127, 117, 90, 49, 0, -49, -90, -117, -127, -117, -90, -49, 0, 49, 90, 117]
HEADING_Y = HEADING_X[12:] + HEADING_X[:12]             # a quarter turn behind


def dots(n):
    """As DOTS, wrapped to 16 bits with sign."""
    return (int(n * 256) + 0x8000) % 0x10000 - 0x8000


@dataclass
class Type:
    dots: int = 0
    width: int = 1
    height: int = 1
    strips: int = 1
    dx: int = 0
    dy: int = 0
    life: int = 0
    flags: int = 0
    every: int = 1
    act: int = 0
    end: int = 0
    edge: int = 0
    info: int = 0

    LAYOUT = "<HBBBhhBBBHHHH"


@dataclass
class Thing:
    type: int = 0                                       # address, 0 = free
    dx: int = 0
    dy: int = 0
    life: int = 0
    x: int = 0
    y: int = 0
    image: int = 0
    until_act: int = 0
    data: int = 0

    LAYOUT = "<HhhBhhBBB"

    @property
    def dot(self):
        """Left and top dot, 0-255."""
        return (self.x >> 8) & 0xFF, (self.y >> 8) & 0xFF


SIZE, TYPE_SIZE = struct.calcsize(Thing.LAYOUT), struct.calcsize(Type.LAYOUT)


class World:
    """The objects in the memory of the stub."""

    def __init__(self, agent):
        self.agent = agent
        agent.call("sizes")
        assert tuple(agent.buf(2)) == (SIZE, TYPE_SIZE)
        agent.call("sdkResetEngine2D")

    def type(self, index, **fields):
        """Sets types[index], result: its address. Functions by their name in the stub."""
        for name in ("act", "end", "edge"):
            if isinstance(fields.get(name), str):
                fields[name] = self.agent.address(fields[name])
        address = self.agent.address("types") + index * TYPE_SIZE
        self.agent.poke(address, struct.pack(Type.LAYOUT, *astuple(Type(**fields))))
        return address

    def address(self, index):
        return self.agent.address("objects") + index * SIZE

    def put(self, index, thing):
        self.agent.poke(self.address(index), struct.pack(Thing.LAYOUT, *astuple(thing)))

    def get(self, index):
        return Thing(*struct.unpack(Thing.LAYOUT, self.agent.peek(self.address(index), SIZE)))

    def all(self):
        return [self.get(index) for index in range(COUNT)]

    def group(self, group):
        """The objects of the group that exist."""
        return [thing for thing in map(self.get, GROUPS[group]) if thing.type]

    def add(self, group, type_index, x, y):
        """The index of the new object, None = no room."""
        address = self.agent.call("sdkAddObject", "BBhh", group, type_index, x, y).ret_word
        index, rest = divmod(address - self.agent.address("objects"), SIZE)
        assert address == 0 or rest == 0 and index in GROUPS[group]
        return index if address else None

    def field(self, width, height, camera_x=0, camera_y=0):
        self.agent.poke(self.agent.address("sdkFieldWidth"), bytes([width, height, camera_x, camera_y]))


class Numbers:
    """The numbers of sdkRandomByte."""

    def __init__(self, seed):
        self.seed = seed or 1

    def __call__(self):
        self.seed ^= self.seed << 7 & 0xFFFF
        self.seed ^= self.seed >> 9
        self.seed ^= self.seed << 8 & 0xFFFF
        return self.seed >> 8
