"""Screenshots for the manual (docs/images). Not part of the suite, run it on its own in this
folder: python3 -m pytest make_screenshots.py -p no:xdist"""

import pytest
from PIL import Image
from conftest import CRAB, HUNTER, MINER, PROJECT, SAUCER

OUT = PROJECT / "docs/images"


def dots(moon):
    return [[int(dot) for dot in row] for row in moon.machine.display()["rows"]]


def png(rows, name, scale=4, border=3):
    w, h = len(rows[0]), len(rows)
    img = Image.new("RGB", (w + 2 * border, h + 2 * border), (178, 190, 160))
    for y, row in enumerate(rows):
        for x, on in enumerate(row):
            if on:
                img.putpixel((x + border, y + border), (30, 35, 30))
    img.resize((img.width * scale, img.height * scale), Image.NEAREST).save(OUT / f"{name}.png")


def test_title(picture):
    png(dots(picture), "title")


def test_select(title):
    png(dots(title), "select")


def test_station(title):
    """After level 6 without a crash: one more rover."""
    title.level(6)
    while not title.get("arriving"):
        title.put("rovers", 5).wait(0.5)
    title.put("rovers", 3).put("hits", 0).put("score", 2340 & 0xFF, 2340 >> 8).wait(9)
    assert title.text[0] == "Station - no crash: +500" and title.text[1].endswith("3+1")
    png(dots(title), "station")


def test_game(way):
    """In the air over a crater, a rock and a saucer ahead."""
    way.put("score", 1250 & 0xFF, 1250 >> 8).crater(12).put("rovers", 3).wait(1.8).tap("8", 0)
    while way.word("score") < 1300:             # the crater is behind the rover
        way.wait(0.05)
    way.drifter(SAUCER).crater(24).put("rovers", 3).wait(0.7)
    way.rock(16).put("rovers", 3).wait(0.5)
    while way.ahead()[0][0] > 80:
        way.wait(0.05)
    way.tap("8", 0.6)
    assert way.get("jumping") and way.drifter_there() and way.get("hits") == 0
    assert [kind for _, _, kind in way.ahead()] == ["crater", "rock"]
    png(dots(way), "game")


@pytest.mark.parametrize("kind, name", [(SAUCER, "saucer"), (CRAB, "crab"), (HUNTER, "hunter"), (MINER, "miner")])
def test_drifter(way, kind, name):
    way.place(88 if kind == CRAB else 30).drifter(kind)
    for _ in range(100):
        way.wait(0.05)
        x = way.bytes("drifters", 3)[2]
        if 50 <= x <= 110:
            break
    assert way.get("hits") == 0
    sky = [row[32:135] for row in dots(way)[:8]]        # between the spare rovers and the score
    used = [n for n in range(len(sky[0])) if any(row[n] for row in sky)]
    first = (used[0] + used[-1] + 1) // 2 - 9
    png([row[first:first + 19] for row in sky], name, 4, 0)
