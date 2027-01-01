"""What is heard, from the audio of the emulator."""

import math
import struct
import wave

import pytest
from conftest import CPU, SAUCER

MODEF = 0xF86B              # b0: BEEP OFF


def samples(path):
    """(rate, samples of the first channel)."""
    with wave.open(str(path)) as file:
        rate, channels = file.getframerate(), file.getnchannels()
        data = file.readframes(file.getnframes())
    return rate, struct.unpack(f"<{len(data) // 2}h", data)[::channels]


def pieces(path, pause):
    """(start, length) of the sounds in milliseconds. pause: what separates two sounds."""
    rate, data = samples(path)
    edges, last = [], 0
    for n, sample in enumerate(data):
        level = 1 if sample > 2500 else -1 if sample < -2500 else 0
        if level and level != last:
            edges.append(n)
            last = level
    result = []
    for n in edges:
        if result and n - result[-1][1] < rate * pause / 1000:
            result[-1][1] = n
        else:
            result.append([n, n])
    return [(a * 1000 / rate, (b - a) * 1000 / rate) for a, b in result]


def record(moon, folder, seconds, *keys, pause=8):
    """The sounds while the keys are tapped."""
    path = folder / "sound.wav"
    moon.machine.command(f"audio {path}")
    moon.machine.run()
    moon.down(*keys).wait(0.06).up(*keys)
    for _ in range(round(seconds * 10)):        # the recorder keeps about a second per wait
        moon.keep().wait(0.1)
    moon.machine.command(f"audio {folder / 'rest.wav'}")
    moon.machine.run()
    return pieces(path, pause)


@pytest.mark.parametrize("key, length", [("space", 14), ("8", 29)], ids=["shot", "jump"])
def test_key(way, tmp_path, key, length):
    sounds = record(way, tmp_path, 1, key)
    assert len(sounds) == 1 and abs(sounds[0][1] - length) < 4


def test_silence(way, tmp_path):
    assert record(way, tmp_path, 1) == []


def test_falling_bomb_is_silent(way, tmp_path):
    way.drifter(SAUCER)
    way.down("4")
    assert record(way, tmp_path, 6) == []


def test_crash(way, tmp_path):
    way.crater(24)
    # The noise is random and can keep the line still for some ms. A piece that is left out takes 25 or more.
    sounds = record(way, tmp_path, 4, pause=20)
    assert len(sounds) == 1 and 450 < sounds[0][1] < 700


def test_sound_off(way, tmp_path):
    way.tap("s")
    assert record(way, tmp_path, 1.5, "space", "8") == []


@pytest.mark.parametrize("off", [True, False])
def test_beep_setting_of_basic(title, off):
    """The game takes over BEEP ON or OFF, S changes it for the game only."""
    title.tap("break", 1)
    title.machine.type("BEEP OFF" if off else "BEEP ON").wait(1)
    title.call().tap("enter")               # the picture comes again
    assert title.get("soundOff") == off
    title.tap("s")
    assert title.get("soundOff") != off
    title.tap("break", 1)
    assert title.machine.peek(CPU, "memory", MODEF, 1)[0] & 1 == off
    assert title.basic_works()


@pytest.mark.parametrize("level, expected, sound", [
    (16, "GCEgEg", True), (16, "", False), (4, "Eg", True), (4, "", False), (1, "", True),
], ids=["end", "end_mute", "checkpoint", "checkpoint_mute", "station"])
def test_fanfare(title, tmp_path, level, expected, sound):
    """The notes after the last level: G C E G, E G. A checkpoint plays the last two, a station none."""
    title.tap("g")
    if not sound:
        title.tap("s")
    title.level(level)
    for _ in range(400):
        if title.get("arriving"):
            break
        title.wait(0.5)
    heard = record(title, tmp_path, 7)
    assert title.text[0].split()[0].strip("!") == {16: "CONGRATULATIONS", 4: "Checkpoint", 1: "Station"}[level]
    if not expected:
        assert heard == []
        return
    length = 160 * (len(expected) - 1) + 800
    assert abs(heard[-1][0] + heard[-1][1] - heard[0][0] - length) < 100
    rate, data = samples(tmp_path / "sound.wav")
    first = round(heard[0][0] * rate / 1000)
    pitch = {"G": 392, "C": 523, "E": 659, "g": 784}

    def strength(part, hertz):
        turn = [2 * math.pi * hertz * n / rate for n in range(len(part))]
        return math.hypot(sum(x * math.cos(a) for x, a in zip(part, turn)),
                          sum(x * math.sin(a) for x, a in zip(part, turn)))

    notes = ""
    for n in range(len(expected)):
        begin = first + round((0.16 * n + 0.06) * rate)
        part = data[begin:begin + rate // 25]
        notes += max(pitch, key=lambda note: strength(part, pitch[note]))
    assert notes == expected
