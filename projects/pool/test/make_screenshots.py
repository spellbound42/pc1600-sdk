"""Pictures for the manual (docs/images). Not part of the suite, run it on its own in this folder:
python3 -m pytest make_screenshots.py -p no:xdist"""

from PIL import Image

from conftest import BALL, CUE, OVER, PROJECT, ROLLING

OUT = PROJECT / "docs/images"


def png(game, name, scale=4, border=3):
    rows = game.machine.display()["rows"]
    w, h = len(rows[0]), len(rows)
    img = Image.new("RGB", (w + 2 * border, h + 2 * border), (178, 190, 160))
    for y, row in enumerate(rows):
        for x, dot in enumerate(row):
            if int(dot):
                img.putpixel((x + border, y + border), (30, 35, 30))
    img.resize((img.width * scale, img.height * scale), Image.NEAREST).save(OUT / f"{name}.png")


def test_title(title):
    png(title, "title")


def test_new_table(game):
    png(game.aim(0, 6).frame(2), "table")


def test_aim(game):
    """Three balls are left, the line leads to one near the corner. A new table shows the best value."""
    game.set("best", 7).tap("space").push("break").pause()
    balls = [CUE, 40, 8, 0, 0], [BALL, 97, 19, 0, 0], [BALL, 70, 4, 0, 0], [BALL, 22, 20, 0, 0]
    game.set("shots", 3).place(*balls).tap("space").finish()
    png(game.place(*balls).aim(11, 5).frame(2), "aim")


def test_record(game):
    game.set("shots", 5).place([CUE, 92, 5, 0, 0], [BALL, 102, 15, 0, 0]).aim(45, 3).tap("space")
    assert game.get("phase") == ROLLING
    game.finish()
    assert game.get("phase") == OVER
    png(game.frame(12), "record")
