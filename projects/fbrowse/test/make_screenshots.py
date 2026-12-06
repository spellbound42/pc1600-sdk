"""Screenshots of FBD.BIN for the manual (docs/images). Not part of the suite, run it on its own
in this folder: python3 -m pytest make_screenshots.py -p no:xdist"""
from pathlib import Path

import pytest
from PIL import Image
from conftest import RAM_MODULE, format_s2, copy_to_s2, start, screen

OUT = Path(__file__).resolve().parents[1] / "docs/images"
pytestmark = pytest.mark.only("FBD")

def png(machine, name, scale=4, border=3):
    rows = machine.display()["rows"]
    w, h = len(rows[0]), len(rows)
    img = Image.new("RGB", (w + 2 * border, h + 2 * border), (178, 190, 160))
    for y, row in enumerate(rows):
        for x, on in enumerate(row):
            if on:
                img.putpixel((x + border, y + border), (30, 35, 30))
    img.resize((img.width * scale, img.height * scale), Image.NEAREST).save(OUT / f"{name}.png")
    print(name, screen(machine))

def machine_with_files(make_machine, s3):
    (s3 / "GAMES").mkdir()
    (s3 / "GAMES" / "PONG.BAS").write_bytes(b'10 PRINT "PONG"\r\n\x1a')
    (s3 / "TOOLS").mkdir()
    mc = format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))
    copy_to_s2(mc, "HELLO.BAS", "GAME.BAS"); copy_to_s2(mc, "DATA.BIN", "TEST.BIN")
    return start(mc)

def test_split(make_machine, s3):
    mc = machine_with_files(make_machine, s3).key("right down down space")
    png(mc, "split")

def test_zoom(make_machine, s3):
    mc = machine_with_files(make_machine, s3).key("right mode down down")
    png(mc, "zoom")

def test_copy(make_machine, s3):
    mc = machine_with_files(make_machine, s3).key("right down down down space space f1")
    png(mc, "copy")

def test_load(make_machine, s3):
    mc = machine_with_files(make_machine, s3).key("right down down down enter")
    png(mc, "load")

def test_hidden(make_machine, s3):
    mc = machine_with_files(make_machine, s3).key("right rsv rcl")
    png(mc, "hidden")

def test_filter(make_machine, s3):
    mc = format_s2(make_machine(slot_2=RAM_MODULE, host_drive=s3))
    copy_to_s2(mc, "HELLO.BAS", "GAME.BAS"); copy_to_s2(mc, "DATA.BIN", "TEST.BIN")
    copy_to_s2(mc, "NOTE.TXT", "README.TXT")
    mc = start(mc).key("f6")
    mc.type("*.B*")
    png(mc.key("mode"), "filter")

def test_filter_split(make_machine, s3):
    mc = machine_with_files(make_machine, s3).key("right f6")
    mc.type("*.BAS")
    png(mc.key("down down"), "filter-split")
