#!/usr/bin/env python3
"""The autopilot: looks for a drive through a level without a crash and records it in drives/.

Usage: pilot.py [LEVEL ...]         all levels without arguments

It looks ahead with the rules of model.py and tries several styles of driving, once without shots
and once with SPACE held. The result proves that a level can be done. It says little about how hard
the level is for a person: the pilot jumps exactly to the frame.

A record holds the events of the level as a checksum, so test_levels.py notices an old one. One
character per frame: . no key, 4, 6; j, b, a the same with the start of a jump.
"""

import os
import sys
import zlib
from multiprocessing import Pool
from pathlib import Path

import model

DRIVES = Path(__file__).resolve().parent / "drives"
CODES = {(0, False): ".", (4, False): "4", (6, False): "6", (0, True): "j", (4, True): "b", (6, True): "a"}
MOVES = {code: move for move, code in CODES.items()}
# The place on the screen it likes, spare frames for a late jump, frames it looks ahead
STYLES = [(home, spare, ahead) for home in (56, 40, 72) for spare in (2, 0) for ahead in (34, 42)]


def checksum(level):
    return f"{zlib.crc32(repr((level.drifters, level.events)).encode()):08x}"


def survive(way, state, fire, frames, key, key_frames, jump_at=None, jump_key=0):
    """Frames without a crash, and the last state."""
    jumping = False
    for n in range(frames):
        if n == jump_at and state.jump < 0:
            jumping = True
            state = model.frame(way, state, jump_key, True, fire)
        elif jumping and state.jump >= 0:
            state = model.frame(way, state, jump_key, False, fire)
        else:
            state = model.frame(way, state, key if n < key_frames else 0, False, fire)
        if model.crash(way, state):
            return n, state
    return frames, state


def decide(way, state, fire, style):
    """On the ground: (key, jump now, key during the jump) of the plan that survives longest."""
    home, spare, ahead = style
    best = None
    for key, key_frames in ((0, 0), (4, 4), (4, 12), (6, 4), (6, 12)):
        frames, last = survive(way, state, fire, ahead, key, key_frames)
        plans = [(frames * 10 - abs(last.pos // 8 - home) / 8 - (key != 0) * .5 + 3, key, False, 0)]
        for jump_key in (0, 4, 6):
            jumps = [survive(way, state, fire, ahead, key, key_frames, at, jump_key) for at in range(12 + spare)]
            for at in range(12):
                frames = sum(jumps[at + late][0] for late in range(spare + 1)) / (spare + 1)
                score = frames * 10 - abs(jumps[at][1].pos // 8 - home) / 8 - (jump_key != 0) * .5
                plans.append((score, key if at else jump_key, at == 0, jump_key))
        for plan in plans:
            if best is None or plan[0] > best[0]:
                best = plan
    return best[1:]


def steer(way, state, fire, style, key):
    """In the air: the key that lands best."""
    def score(new):
        frames, _ = survive(way, state, fire, 30, new, 16)
        _, last = survive(way, state, fire, 16, new, 16)
        return frames, new == key, -abs(last.pos // 8 - style[0]), new
    return max(score(new) for new in (0, 4, 6))[3]


def drive(job):
    """(level number, fire, moves), moves None after a crash."""
    level, fire, style = job
    way = model.Way(level)
    state = model.start(way)
    moves, key = [], 0
    while state.left < way.end - model.SCREEN:
        jump = False
        if len(moves) < 12:                 # the station drives
            key = 0
        elif state.jump >= 0:
            if len(moves) % 2 == 0:
                key = steer(way, state, fire, style, key)
        elif len(moves) % 2 == 0 or way.near[state.left + state.pos // 8 + 10] or state.mines:
            key, jump, _ = decide(way, state, fire, style)
        state = model.frame(way, state, key, jump, fire)
        moves.append((key, jump))
        if model.crash(way, state):
            return level.number, fire, None
    return level.number, fire, moves


def path(number, fire):
    return DRIVES / f"level{number:02d}{'_fire' if fire else ''}.txt"


def load(level, fire):
    """The recorded moves, or None. Raises ValueError if the level has changed since."""
    file = path(level.number, fire)
    if not file.exists():
        return None
    check, *lines = file.read_text().split()
    if check != checksum(level):
        raise ValueError(f"level {level.number} has changed: run test/pilot.py {level.number}")
    return [MOVES[code] for code in "".join(lines)]


def main():
    wanted = [int(n) for n in sys.argv[1:]]
    levels = [level for level in model.levels() if not wanted or level.number in wanted]
    jobs = [(level, fire, style) for level in levels for fire in (False, True) for style in STYLES]
    found = {}
    with Pool(max(1, int(os.environ.get("JOBS", (os.cpu_count() or 2) - 1)))) as pool:
        for number, fire, moves in pool.imap_unordered(drive, jobs):
            count, first = found.get((number, fire), (0, None))
            found[number, fire] = (count + (moves is not None), first or moves)
    DRIVES.mkdir(exist_ok=True)
    for level in levels:
        for fire in (False, True):
            count, moves = found[level.number, fire]
            print(f"level {level.number:2d} {'with' if fire else 'no  '} shots: "
                  f"{count} of {len(STYLES)} styles without a crash")
            file = path(level.number, fire)
            if moves:
                text = "".join(CODES[move] for move in moves)
                lines = [text[n:n + 80] for n in range(0, len(text), 80)]
                file.write_text("\n".join([checksum(level), *lines]) + "\n")
            elif file.exists():
                file.unlink()


if __name__ == "__main__":
    main()
