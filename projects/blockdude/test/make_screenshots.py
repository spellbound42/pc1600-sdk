"""Screenshots for the manual (docs/images). Not part of the suite, run it on its own in this
folder: python3 -m pytest make_screenshots.py -p no:xdist"""
from pathlib import Path

from PIL import Image
from conftest import Level, keys, keys_timed, lcd_dots
from test_game import LEVEL_1

OUT = Path(__file__).resolve().parents[1] / "docs/images"


def png(machine, name, scale=4, border=3):
    rows = machine.display()["rows"]
    w, h = len(rows[0]), len(rows)
    img = Image.new("RGB", (w + 2 * border, h + 2 * border), (178, 190, 160))
    for y, row in enumerate(rows):
        for x, on in enumerate(row):
            if on:
                img.putpixel((x + border, y + border), (30, 35, 30))
    img.resize((img.width * scale, img.height * scale), Image.NEAREST).save(OUT / f"{name}.png")


def door_shown(machine, expected):
    """Waits for the blink phase with the door shown, compared right of the left 12 dots."""
    for _ in range(10):
        if [row[12:] for row in lcd_dots(machine)] == [row[12:] for row in expected]:
            return machine
        machine.wait(0.1)
    raise AssertionError("door not shown")


def test_game(game):
    png(keys(game, "left space left"), "game")


def test_zoom(game):
    keys(game, LEVEL_1 + " space")
    png(door_shown(keys_timed(game, "mode"), Level(2).zoom_dots()), "zoom")


def test_select(title):
    png(door_shown(keys_timed(title, "space"), Level(1).zoom_dots()), "select")
