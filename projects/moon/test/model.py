"""The rules of MOON ROVER in Python, frame by frame as in main.c: rover, ground, drifters, bombs, shots.

The autopilot (pilot.py) plans with them. test_levels.py drives its plans in the emulator, so a
difference between this model and the game shows up there as a crash.
"""

import re
from collections import namedtuple
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[1]
MAIN = (PROJECT / "main.c").read_text()
LEVELS = (PROJECT / "levels.c").read_text()

SCREEN = 156
STEP = 4                        # dots the ground moves per frame
JUMP = [0, 2, 4, 6, 8, 9, 9, 10, 10, 10, 9, 9, 8, 6, 4, 2]
CORE = 16                       # width of a hard core
MINE_CRATER = 16
MINE_ROOM = 48
WHEELS = (3, 7, 12)
SAUCER, CRAB, HUNTER, MINER = range(4)
KINDS = {"SAUCER": SAUCER, "CRAB": CRAB, "HUNTER": HUNTER, "MINER": MINER}
SPEED = {SAUCER: -2, CRAB: 2, HUNTER: -4, MINER: -2}
BEHIND, AHEAD, MINE = range(3)  # kinds of bombs
ROVER = [[int(x, 16) for x in re.findall(r"0x..", line)] for line in
         re.search(r"rover\[2\]\[ROVER_W\] = \{\n(.*?)\n\};", MAIN, re.S)[1].splitlines()]

Event = namedtuple("Event", "gap kind width")


class Level:
    """A level of levels.c: name, events, most drifters at the same time."""

    def __init__(self, number, name, array, drifters):
        self.number, self.name, self.drifters = number, name, drifters
        body = re.search(rf"Event {array}\[\] = \{{(.*?)\}};", LEVELS, re.S)[1]
        self.events = [Event(int(gap), kind, int(width or 0))
                       for kind, gap, width in re.findall(r"(\w+)\((\d+)(?:, (\d+))?\)", body)]

    def placed(self):
        """The events with their place on the way: (column, event)."""
        x, result = 0, []
        for event in self.events:
            x += event.gap
            result.append((x, event))
            x += event.width
        return result


def levels():
    table = LEVELS[LEVELS.index("const Level levels[]"):]
    return [Level(n, name, array, int(drifters)) for n, (name, array, drifters) in
            enumerate(re.findall(r'\{"([^"]+)", (\w+), \w+, (\d)\}', table), 1)]


class Way:
    """The ground of a level, as columns from the left edge of the screen at the start."""

    def __init__(self, level):
        self.drifters = level.drifters
        self.ground = {}        # column: c crater, r rock, k its corner, H hard core
        self.soft = {}          # column: index of the rock that shots wear
        self.rocks = []         # (first column, end of the soft part)
        self.launches = []      # (column, kind of the drifter)
        for x, (_, kind, width) in level.placed():
            if kind == "CRATER":
                self.ground.update(dict.fromkeys(range(x, x + width - 1), "c"))
            elif kind in ("ROCK", "HARD_ROCK"):
                core = x + width - CORE if kind == "HARD_ROCK" else x + width
                for column in range(x, x + width):
                    self.ground[column] = "H" if column >= core else "k" if column in (x, x + width - 1) else "r"
                for column in range(x, core):
                    self.soft[column] = len(self.rocks)
                self.rocks.append((x, core))
            elif kind in KINDS:
                self.launches.append((x, KINDS[kind]))
            else:
                self.end = x
        self.near = bytearray(self.end + 400)   # 1: an obstacle under a rover that begins there
        for column in self.ground:
            for x in range(max(0, column - 14), column + 1):
                self.near[x] = 1

    def at(self, column, fronts):
        """What is at the column. fronts: for each rock the first column that is left of it."""
        kind = self.ground.get(column)
        rock = self.soft.get(column)
        if kind is None or rock is None:
            return kind
        front = fronts[rock]
        return None if column < front else "k" if column == front else kind


# pos, speed in 1/8 dots, jump: frame of the jump or -1, left: way so far in dots
# drifters: (x, kind, bombs left or -frames of the explosion, column of the second bomb)
# bombs: (x, y, kind). shots: (reload, dash x, dash y or None, beam x, beam y or None)
State = namedtuple("State", "pos speed jump left drifters bombs launched mines shots fronts")


def start(way):
    return State(52 * 8, 0, -1, 0, (), (), 0, (), (0, 0, None, 0, None), tuple(a for a, _ in way.rocks))


def move_rover(pos, speed, jump, key):
    if jump >= 0:
        if key == 4 and speed > -16:
            speed -= 2
        elif key == 6 and speed < 12:
            speed += 2
    elif key == 4:
        speed = -16
    elif key == 6:
        speed = max(speed, 0)
        speed += 2 if speed < 12 else 0
    else:
        speed = speed - 4 if speed >= 4 else speed + 4 if speed <= -4 else 0
    pos += speed
    if pos < 30 * 8:
        return 30 * 8, 0
    if pos > 88 * 8:
        return 88 * 8, 0
    return pos, speed


def move_shots(way, state, left, drifters, bombs):
    reload, dash_x, dash_y, beam_x, beam_y = state.shots
    fronts = state.fronts
    reload = max(0, reload - 1)
    if dash_y is not None:
        dash_x += 6
        if dash_x > 144:
            dash_y = None
        elif dash_y >= 21:
            for column in range(left + dash_x, left + dash_x + 12):
                kind = way.at(column, fronts)
                if kind in ("r", "k"):
                    rock = way.soft[column]
                    front = min(fronts[rock] + 8, way.rocks[rock][1], left + SCREEN)
                    fronts = fronts[:rock] + (front,) + fronts[rock + 1:]
                if kind and kind != "c":
                    dash_y = None
                    break
    if beam_y is not None:
        for bomb in bombs:
            if beam_y < bomb[1] + 4 and bomb[1] < beam_y + 9 and 0 <= beam_x + 1 - bomb[0] < 5:
                bombs.remove(bomb)
                beam_y = None
                break
    if beam_y is not None and beam_y < 10:
        for n, (x, kind, count, _) in enumerate(drifters):
            if count >= 0 and 0 <= beam_x + 1 - x < 14:
                drifters[n] = (x, kind, -5, 0)
                beam_y = None
                break
    if beam_y is not None:
        beam_y = None if beam_y < 4 else beam_y - 4
    return (reload, dash_x, dash_y, beam_x, beam_y), fronts


def shoot(shots, x, top):
    reload, dash_x, dash_y, beam_x, beam_y = shots
    if reload == 0 and (dash_y is None or beam_y is None):
        if beam_y is None:
            beam_x, beam_y = x + 7, max(top - 5, 0)
        if dash_y is None:
            dash_x, dash_y = x + 15, top + 4
        reload = 4
    return reload, dash_x, dash_y, beam_x, beam_y


def move_drifters(drifters, bombs, rover):
    """Moves the drifters and appends the bombs they drop."""
    result = []
    for x, kind, count, second in drifters:
        if count < 0:
            if count < -1:
                result.append((x, kind, count + 1, second))
            continue
        x += SPEED[kind]
        if x <= -13 or x > SCREEN:
            continue
        if x >= 0 and count:
            if kind == MINER:
                drop = MINE if x <= rover + 68 else None
            elif kind == CRAB:
                drop = BEHIND if (x + 16 >= rover if count == 2 else x >= second) else None
                if count == 2:
                    second = x + 10
            else:
                drop = AHEAD if x <= rover + (16 if rover >= 38 else 20) else None
            if drop is not None:
                bombs.append((x + 5, 6, drop))
                count -= 1
        result.append((x, kind, count, second))
    return tuple(result)


def move_bombs(way, bombs, mines, left):
    result = []
    for x, y, kind in bombs:
        x += 1 if kind == BEHIND else -1
        y += 1
        if y <= 22:
            result.append((x, y, kind))
        elif kind == MINE:
            crater = left + min(x - 6, SCREEN - MINE_CRATER)
            first, last = crater - MINE_ROOM, min(crater + MINE_ROOM + MINE_CRATER, left + SCREEN)
            if not any(way.near[c] for c in range(first + 14, last)) and all(abs(crater - m) >= 64 for m in mines):
                mines += (crater,)
    return tuple(result), mines


def touches_ground(way, state):
    x = state.left + state.pos // 8
    if not way.near[x]:
        return False
    if state.jump < 0 and any(way.at(x + wheel, state.fronts) == "c" for wheel in WHEELS):
        return True
    top = 18 - (JUMP[state.jump] if state.jump >= 0 else 0)
    rows = {"r": 0b11111 << 21, "k": 0b1111 << 22, "H": 0b111111 << 20}
    sprite = ROVER[(state.left >> 2) & 1]
    return any((sprite[i] << top) & rows.get(way.at(x + i, state.fronts), 0) for i in range(15))


def crash(way, state):
    """None, or what the rover crashed into."""
    x = state.pos // 8
    top = 18 - (JUMP[state.jump] if state.jump >= 0 else 0)
    if any(by + 4 > top + 1 and by < top + 8 and 0 <= x + 10 - bx < 10 for bx, by, _ in state.bombs):
        return "bomb"
    if state.jump < 0 and any(m <= state.left + x + wheel < m + MINE_CRATER - 1
                              for m in state.mines[-3:] for wheel in WHEELS):
        return "mine"
    return "ground" if touches_ground(way, state) else None


def frame(way, state, key, jump, fire):
    """The next state. key: 0, 4 or 6; jump: 8 pressed; fire: SPACE held since the start."""
    jump_pos = 0 if jump and state.jump < 0 else state.jump
    pos, speed = move_rover(state.pos, state.speed, jump_pos, key)
    left = state.left + STEP
    if jump_pos >= 0:
        jump_pos = jump_pos + 1 if jump_pos + 1 < len(JUMP) else -1
    drifters, bombs, launched = list(state.drifters), list(state.bombs), state.launched
    while launched < len(way.launches) and left + SCREEN >= way.launches[launched][0]:
        if len(drifters) < way.drifters:
            kind = way.launches[launched][1]
            drifters.append((-13, kind, 2, 0) if kind == CRAB else (SCREEN, kind, 1, 0))
        launched += 1
    shots, fronts = state.shots, state.fronts
    if fire:
        shots, fronts = move_shots(way, state, left, drifters, bombs)
    rover = pos // 8
    drifters = move_drifters(drifters, bombs, rover)
    bombs, mines = move_bombs(way, bombs, state.mines, left)
    if fire and left > 44:      # the station locks the keys before
        shots = shoot(shots, rover, 18 - (JUMP[jump_pos] if jump_pos >= 0 else 0))
    return State(pos, speed, jump_pos, left, drifters, bombs, launched, mines, shots, fronts)
