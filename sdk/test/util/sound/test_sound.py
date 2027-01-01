"""util/sound: what is heard, from the audio of the emulator, and how long it takes."""

import math
import struct
import subprocess
import wave
from operator import mul

import pytest

import stubs
from sdkcall import CPU

EFFECTS = ["tone500", "tone1000", "tone4000", "glide", "hiss", "falling", "rising", "twoParts", "empty", "engine",
           None]
BUZ_TONE, BUZ_ENABLE = 0x80, 0x40       # port &18
RATE, LOUD = 48000, 2500                # the audio of the emulator


def port18(agent):
    return agent.machine.peek(CPU, "io-written", 0x18, 1)[0]


def event(agent, name, rank=1):
    agent.call("sdkStartEventSound", "BB", EFFECTS.index(name), rank)


def background(agent, name):
    agent.call("sdkSetBackgroundSound", "B", EFFECTS.index(name))


class Recorder:
    """What a call plays, from the audio of the emulator."""

    def __init__(self, agent, folder):
        self.agent, self.folder, self.number = agent, folder, 0

    def __call__(self, name="sdkPlaySoundFrame", fmt="", *args):
        """The samples from the first to the last loud one, [] = silent."""
        self.number += 1
        path = self.folder / f"{self.number}.wav"
        self.agent.machine.command(f"audio {path}")
        self.agent.call(name, fmt, *args)
        self.seconds = self.agent.seconds
        self.agent.idle(0.02)
        self.agent.machine.command(f"audio {self.folder / 'rest.wav'}")
        self.agent.idle(0.02)                                 # the file is complete once the machine runs on
        with wave.open(str(path)) as file:
            assert file.getframerate() == RATE
            channels, data = file.getnchannels(), file.readframes(file.getnframes())
        samples = struct.unpack(f"<{len(data) // 2}h", data)[::channels]
        loud = [n for n, sample in enumerate(samples) if abs(sample) > LOUD]
        return samples[loud[0]:loud[-1] + 1] if loud else []


@pytest.fixture
def heard(agent, tmp_path):
    return Recorder(agent, tmp_path)


def likeness(samples, lag):
    """How much the sound repeats after lag samples, 1 = exactly."""
    a, b = samples[:-lag], samples[lag:]
    return sum(map(mul, a, b)) / math.sqrt(sum(map(mul, a, a)) * sum(map(mul, b, b)))


def period(samples):
    """The period in samples: the shortest lag that fits nearly as well as the best one. The emulator lets the
    buzzer ring on at about 4.4 kHz after each change of the line, so the changes cannot be counted. The
    multiples of the period give its fraction."""
    fit = {lag: likeness(samples, lag) for lag in range(RATE // 5000, RATE // 220)}
    lag = next(lag for lag in fit if fit[lag] > 0.93 * max(fit.values())
               and fit[lag] >= max(fit.get(lag - 1, 0), fit.get(lag + 1, 0)))
    for n in range(2, min(len(samples) // 3, 400) // lag + 1):
        near = round(lag * n)
        lag = max(range(near - 1, near + 2), key=lambda lag: likeness(samples, lag)) / n
    return lag


def pitch(samples):
    """Hz of a tone, 0 = silent."""
    return RATE / period(samples) if samples else 0


def frames(heard, count):
    """The pitch of each of the next frames, 0 = silent."""
    return [round(pitch(heard())) for _ in range(count)]


def about(*values):
    """The pitch is up to 7 % higher than given: the macros count the time the interrupts take."""
    return pytest.approx([1.035 * value for value in values], rel=0.037)


# ── pieces ─────────────────────────────────────────────────────────────

@pytest.mark.parametrize("name,hertz,seconds", [
    ("tone500", 500, 0.1), ("tone1000", 1000, 0.1), ("tone4000", 4000, 0.03)])
def test_tone(heard, name, hertz, seconds):
    assert [pitch(heard("sdkPlaySound", "B", EFFECTS.index(name)))] == about(hertz)
    assert heard.seconds == pytest.approx(seconds, abs=0.006)


def test_tone_glides(heard):
    """Evenly in the delay: 1 ms to 1/3 ms for a half wave."""
    samples = heard("sdkPlaySound", "B", EFFECTS.index("glide"))
    part = RATE // 100
    assert pitch(samples[:part]) == pytest.approx(520, rel=0.1)
    assert pitch(samples[-part:]) == pytest.approx(1400, rel=0.1)
    assert heard.seconds == pytest.approx(0.1, abs=0.006)


def test_noise(heard):
    """Repeats nowhere, a tone does."""
    noise = heard("sdkPlaySound", "B", EFFECTS.index("hiss"))
    assert heard.seconds == pytest.approx(0.04, abs=0.006)
    assert max(likeness(noise, lag) for lag in range(20, 200)) < 0.5
    tone = heard("sdkPlaySound", "B", EFFECTS.index("tone500"))
    assert max(likeness(tone, lag) for lag in range(20, 200)) > 0.8


# ── whole effects ──────────────────────────────────────────────────────

def test_play_all_parts(agent):
    agent.call("sdkPlaySound", "B", EFFECTS.index("twoParts"))
    assert agent.seconds == pytest.approx(0.1, abs=0.006)


@pytest.mark.parametrize("name", ["empty", None])
def test_play_nothing(agent, heard, name):
    assert heard("sdkPlaySound", "B", EFFECTS.index(name)) == []


def test_play_leaves_the_roles_alone(agent, heard):
    event(agent, "twoParts")
    background(agent, "engine")
    assert frames(heard, 1) == about(1000)
    agent.call("sdkPlaySound", "B", EFFECTS.index("tone4000"))
    assert frames(heard, 5) == about(1000, 2000, 2000, 2000, 1000)


# ── event ──────────────────────────────────────────────────────────────

def test_event_plays_one_piece_per_frame(agent, heard):
    event(agent, "twoParts")
    assert frames(heard, 7) == about(1000, 1000, 2000, 2000, 2000, 0, 0)


def test_frame_takes_the_time_of_its_piece(agent):
    event(agent, "twoParts")
    agent.call("sdkPlaySoundFrame")
    assert agent.seconds == pytest.approx(0.02, abs=0.006)


def test_silence_takes_no_time(agent):
    agent.call("sdkPlaySoundFrame")
    assert agent.seconds < 0.001


@pytest.mark.parametrize("name,ends", [("falling", (2000, 1111)), ("rising", (1000, 1667))])
def test_pitch_moves_over_the_frames(agent, heard, name, ends):
    """The delay moves evenly, the pieces stay about equally long."""
    event(agent, name)
    pitches, times = [], []
    for _ in range(5):
        pitches.append(pitch(heard()))
        times.append(heard.seconds)
    assert [pitches[0], pitches[-1]] == about(*ends)
    assert pitches == sorted(pitches, reverse=name == "falling")
    assert all(0.018 < time < 0.026 for time in times)        # an interrupt can take 5 ms
    assert heard() == []


@pytest.mark.parametrize("rank,replaced", [(2, True), (1, True), (0, False)])
def test_rank(agent, heard, rank, replaced):
    event(agent, "twoParts", 1)
    frames(heard, 1)
    event(agent, "tone4000", rank)
    assert frames(heard, 1) == about(4000 if replaced else 1000)


def test_rank_ends_with_the_event(agent, heard):
    event(agent, "tone1000", 255)
    frames(heard, 1)
    event(agent, "tone500", 0)
    assert frames(heard, 1) == about(500)


@pytest.mark.parametrize("rank,silent", [(1, True), (0, False)])
def test_no_event(agent, heard, rank, silent):
    event(agent, "twoParts", 1)
    event(agent, None, rank)
    assert (frames(heard, 1) == [0]) is silent


# ── background ─────────────────────────────────────────────────────────

def test_background_repeats(agent, heard):
    background(agent, "engine")
    assert frames(heard, 5) == about(500, 1000, 500, 1000, 500)


def test_background_set_again_goes_on(agent, heard):
    background(agent, "engine")
    assert frames(heard, 1) == about(500)
    background(agent, "engine")
    assert frames(heard, 1) == about(1000)


def test_background_replaced_and_off(agent, heard):
    background(agent, "engine")
    frames(heard, 1)
    background(agent, "tone4000")
    assert frames(heard, 2) == about(4000, 4000)
    background(agent, None)
    assert frames(heard, 1) == [0]
    background(agent, "engine")
    assert frames(heard, 1) == about(500)                     # from its beginning


def test_empty_background(agent, heard):
    background(agent, "empty")
    assert frames(heard, 2) == [0, 0]


def test_background_goes_on_unheard(agent, heard):
    background(agent, "engine")
    event(agent, "tone4000")
    assert frames(heard, 3) == about(4000, 1000, 500)


def test_stop(agent, heard):
    background(agent, "engine")
    event(agent, "twoParts", 255)
    agent.call("sdkStopSounds")
    assert frames(heard, 2) == [0, 0]
    background(agent, "engine")
    event(agent, "tone4000", 0)
    assert frames(heard, 2) == about(4000, 1000)


# ── the machine ────────────────────────────────────────────────────────

@pytest.mark.parametrize("name", ["tone1000", "hiss"])
@pytest.mark.parametrize("off", [False, True])
def test_port_bits(agent, name, off):
    """The line rests at 1, BEEP OFF stays."""
    agent.call("BONOFF", "B", off)
    agent.call("sdkPlaySound", "B", EFFECTS.index(name))
    assert port18(agent) & BUZ_TONE
    assert bool(port18(agent) & BUZ_ENABLE) is not off


def test_beep_off_takes_the_same_time(agent):
    agent.call("sdkPlaySound", "B", EFFECTS.index("twoParts"))
    on = agent.seconds
    agent.call("BONOFF", "B", True)
    agent.call("sdkPlaySound", "B", EFFECTS.index("twoParts"))
    assert agent.seconds == pytest.approx(on, abs=0.006)


def test_ticks_go_on(agent):
    agent.call("sdkStartTicks")
    start = agent.peek(agent.address("sdkTicks"))[0]
    agent.call("sdkPlaySound", "B", EFFECTS.index("tone1000"))
    assert 6 <= (agent.peek(agent.address("sdkTicks"))[0] - start) & 0xFF <= 7


# ── limits, reported by the compiler ───────────────────────────────────

def warnings(folder, part):
    source = folder / "part.c"
    source.write_text(f'#include "PC1600.h"\nconst SoundPart effect[] = {{\n    {part},\n    SOUND_END }};\n')
    run = subprocess.run(["sdcc", "-mz80", f"-I{stubs.SDK / 'include'}", "-c", "-o", str(folder / "part.rel"),
                          str(source)], capture_output=True, text=True)
    assert run.returncode == 0
    return run.stdout + run.stderr


@pytest.mark.parametrize("part", [
    "SOUND_TONE(20, 242, 242, 1, 242)", "SOUND_TONE(30, 4250, 4250, 1, 4250)", "SOUND_NOISE(20, 480, 480, 1, 480)",
    "SOUND_NOISE(30, 8500, 8500, 1, 8500)", "SOUND_TONE(20, 1000, 2000, 255, 1000)",
    "SOUND_NOISE(30, 2500, 2000, 14, 1450)"])
def test_no_warning_within_the_limits(tmp_path, part):
    assert warnings(tmp_path, part) == ""


@pytest.mark.parametrize("part", [
    "SOUND_TONE(20, 240, 240, 1, 240)",       # too low
    "SOUND_TONE(20, 1000, 240, 1, 1000)",     # glides too low
    "SOUND_TONE(20, 1000, 1000, 5, 240)",     # moves too low
    "SOUND_TONE(20, 400, 300, 5, 250)",       # the last piece glides too low
    "SOUND_NOISE(20, 475, 475, 1, 475)",
    "SOUND_TONE(30, 4300, 4300, 1, 4300)",    # too many half waves
    "SOUND_NOISE(30, 8600, 8600, 1, 8600)",
    "SOUND_TONE(20, 1000, 1000, 20, 9000)",   # too many at the end
    "SOUND_TONE(1, 300, 300, 1, 300)",        # not one half wave
    "SOUND_TONE(20, 1000, 1000, 0, 1000)", "SOUND_TONE(20, 1000, 1000, 256, 1000)"])
def test_warning_beyond_the_limits(tmp_path, part):
    """With the line of the part."""
    text = warnings(tmp_path, part)
    assert "part.c:3: warning 122: dividing by 0" in text
