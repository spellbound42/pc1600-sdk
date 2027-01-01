"""Screenshots for the manual (docs/images). Not part of the suite, run it on its own in this
folder: python3 -m pytest make_screenshots.py -p no:xdist"""

from PIL import Image
from test_gpadtest import DOWN, EAST, PROJECT, START, TL, start

OUT = PROJECT / "docs/images"


def png(rows, name, scale=4, border=3):
    w, h = len(rows[0]), len(rows)
    img = Image.new("RGB", (w + 2 * border, h + 2 * border), (178, 190, 160))
    for y, row in enumerate(rows):
        for x, on in enumerate(row):
            if on:
                img.putpixel((x + border, y + border), (30, 35, 30))
    img.resize((img.width * scale, img.height * scale), Image.NEAREST).save(OUT / f"{name}.png")


def test_idle(make_machine):
    png(start(make_machine()).dots(), "idle")


def test_active(make_machine):
    # left stick up right, D-pad down: the joystick port shows right and down, the D-pad has priority per axis
    png(start(make_machine(), leftX=13, leftY=2, rightX=5, rightY=10, tl2=6, tr2=15, buttons=EAST | TL | START,
              dpad=DOWN, joystick=0x08 | 0x10 | 0x80 | 0x02).dots(), "active")

