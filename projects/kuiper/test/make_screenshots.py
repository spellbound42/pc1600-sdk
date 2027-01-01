"""Pictures for the manual (docs/images). Not part of the suite, run it on its own in this folder:
python3 -m pytest make_screenshots.py -p no:xdist"""

import sys

import pytest
from PIL import Image

from conftest import PROJECT

sys.path.insert(0, str(PROJECT))
from packsprites import read_sprites  # noqa: E402

OUT = PROJECT / "docs/images"


def png(rows, name, scale=4, border=3):
    """rows: 1 or # = dark"""
    w, h = len(rows[0]), len(rows)
    img = Image.new("RGB", (w + 2 * border, h + 2 * border), (178, 190, 160))
    for y, row in enumerate(rows):
        for x, dot in enumerate(row):
            if dot in "1#":
                img.putpixel((x + border, y + border), (30, 35, 30))
    img.resize((img.width * scale, img.height * scale), Image.NEAREST).save(OUT / f"{name}.png")


def lcd(game):
    return ["".join(str(int(dot)) for dot in row) for row in game.machine.display()["rows"]]


def test_title(title):
    assert title.title_there()
    png(lcd(title), "title")


def test_pages(game):
    """The page after the second stage and, after BREAK there, the start page."""
    game.frame().put("stage", 1).put("wave", 3).put("sdkScore", 2840 & 0xFF, 2840 >> 8).no_asteroids().run(3)
    game.shows("Stage done", "Score  2840   Ships 3+1", "Next: Haumea 43 AU")
    png(lcd(game), "stage")
    game.tap("on").shows("Haumea 43 AU", "Best  2840")
    png(lcd(game), "select")


def test_game(ship):
    """Haumea: a ship under thrust shoots at a stone, a saucer comes from the left."""
    ship.put("stage", 2).put("sdkScore", 2840 & 0xFF, 2840 >> 8).put("heading", 30).asteroid("big", 122, 1)
    for number, (kind, x, y) in enumerate((("ice", 40, 20), ("mid", 100, 21), ("small", 14, 12)), 1):
        address = ship.at[kind + "Type"]
        ship.put("asteroids", address & 0xFF, address >> 8, 0, 0, 0, 0, 0, 0, x, 0, y, 0, 1, 0, offset=14 * number)
    ship.place("ship", "ship", 62, 17).place("saucer", "saucer", 26, 3).down("8").frame(2)
    ship.down("space").frame(2).up("space").frame(2).down("space").frame(3)
    assert ship.things("ship")[0].type == "ship" and ship.things("flame")[0].type == "flame"
    assert len(ship.asteroids()) == 4 and ship.things("saucer")[0].type == "saucer"
    png(lcd(ship), "game")


@pytest.mark.parametrize("sprite, name", [("bigDots", "stone"), ("iceDots", "ice"), ("ironDots", "iron"),
                                          ("saucerDots", "saucer"), ("hunterDots", "hunter")])
def test_object(sprite, name):
    """In the middle of 16 x 14 dots."""
    rows = read_sprites(PROJECT / "sprites.txt")[sprite][0]
    left, top = (16 - len(rows[0])) // 2, (14 - len(rows)) // 2
    rows = ["." * left + "".join(row) + "." * (16 - left - len(row)) for row in rows]
    png(["." * 16] * top + rows + ["." * 16] * (14 - top - len(rows)), name, 4, 0)
