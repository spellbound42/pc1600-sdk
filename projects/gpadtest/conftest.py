"""Checks of the GPADTEST suite before it runs. The tests replace sdkDetectGamepad and
sdkReadGamepad in the emulator's memory, so they rely on the build, the layout of GamepadState and the calling convention."""

import re
from pathlib import Path

import pytest

pytest_plugins = ["calcu_testkit"]

PROJECT = Path(__file__).resolve().parent
BINARY = PROJECT / "GPADTEST.BIN"
MAP = PROJECT / "build/GPADTEST.map"
SDK = PROJECT.parents[1] / "sdk"
ASM = SDK / "build/util/gamepad/sdkReadGamepad.asm"
HEADER = SDK / "include/util/gamepad.h"
DATA_LIMIT = 0xEBD7         # the work area of the CE-1600F begins here

# GamepadState as the tests write it, one byte each
FIELDS = ["joystick", "leftX", "leftY", "rightX", "rightY", "tl2", "tr2", "buttons", "dpad"]
PATCH_SIZE = 10             # code written over sdkReadGamepad


def symbol(name):
    return int(re.search(rf"^\s+([0-9A-F]{{8}})\s+{name}\s", MAP.read_text(), re.M)[1], 16)


def table_address():
    """Free RAM behind the data of the program, for the state the tests write."""
    return symbol("s__DATA") + symbol("l__DATA")


def state_fields():
    """The fields of GamepadState of the SDK, in order; None if one is not a byte."""
    body = re.search(r"typedef struct \{(.*?)\} GamepadState;", HEADER.read_text(), re.S)[1]
    fields = []
    for line in body.splitlines():
        line = line.split("//")[0].strip()
        if not line:
            continue
        type_, names = line.split(maxsplit=1)
        if type_ not in ("BYTE", "UCHAR", "USHORT8"):
            return None
        fields += [name.strip() for name in names.rstrip(";").split(",")]
    return fields


def code_after(address):
    """Address of the next code symbol behind address in the map."""
    found = [int(m[1], 16) for m in re.finditer(r"^\s+([0-9A-F]{8})\s+_\w+\s", MAP.read_text(), re.M)]
    return min(a for a in found if a > address)


def pytest_sessionstart(session):
    def stop(reason):
        pytest.exit(f"GPADTEST suite: {reason}", 1)

    sources = [*PROJECT.glob("*.c"), PROJECT / "Makefile", SDK / "src/util/gamepad.c", HEADER]
    for built, made_from in ((BINARY, sources), (MAP, sources), (ASM, [SDK / "src/util/gamepad.c", HEADER])):
        if not built.exists() or any(s.stat().st_mtime > built.stat().st_mtime for s in made_from):
            stop(f"{built.name} is missing or older than its sources: run make in projects/gpadtest")
    if state_fields() != FIELDS:
        stop(f"GamepadState of the SDK is not {FIELDS}, one byte each: adapt FIELDS in conftest.py")
    lines = ASM.read_text().split("_sdkReadGamepad::\n", 1)[1].splitlines()
    code = [" ".join(line.split(";")[0].split()) for line in lines[:12]]
    if not ("ex de, hl" in code or {"ld c, l", "ld b, h"} <= set(code)):
        stop("sdkReadGamepad does not begin with a copy of HL: is the pointer to the state still passed there?")
    read = symbol("_sdkReadGamepad")
    if code_after(read) - read < PATCH_SIZE:
        stop("sdkReadGamepad is shorter than the code the tests write over it")
    if table_address() + len(FIELDS) > DATA_LIMIT:
        stop("no free RAM behind the data for the state the tests write")
