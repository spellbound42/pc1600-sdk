"""Fixtures and helpers of the FB suite.

Run in this folder after make: python3 -m pytest -n auto
"""

import re
import shutil
from pathlib import Path

import pytest

pytest_plugins = ["calcu_testkit"]

PROJECT = Path(__file__).resolve().parents[1]
S3_TEMPLATE = Path(__file__).resolve().parent / "s3"
RAM_MODULE = "$emu/ram-256k.module.yaml"


CE1600F_AREA = 0xEBD7       # a CE-1600F takes 1065 bytes below the work area (PTR5, PTRG)
ENTRY_SIZE = 12
S1_MODULE = "CE-161"        # 16 KB of RAM in S1, extension memory S0 from &8000


class Variant:
    """A variant of FB (Makefile): binary, map, start address, entries per pane with a CE-1600F
    at least and without at most, end of the code at most."""

    def __init__(self, name, build, start, min_entries, max_entries, code_limit):
        self.name = name
        self.binary = PROJECT / f"{name}.BIN"
        self.map = PROJECT / build / f"{name}.map"
        self.start = start
        self.min_entries = min_entries
        self.max_entries = max_entries
        self.code_limit = code_limit


VARIANTS = {
    "FB": Variant("FB", "build", 0xC0C5, 32, 64, 0xF000),
    "FBD": Variant("FBD", "build/fbd", 0x80C5, 128, 128, 0xC000),     # the code stays in S0
}


def memory_layout(variant):
    """Areas of the link map: name -> (start, end). End is the first address behind the area."""
    areas = {}
    for line in variant.map.read_text().splitlines():
        match = re.match(r"^(_\w+)\s+([0-9A-F]{8})\s+([0-9A-F]{8}) =", line)
        if match and int(match[3], 16):
            start = int(match[2], 16)
            areas[match[1]] = (start, start + int(match[3], 16))
    return areas


def layout_error(variant):
    """Text of a memory layout error, or None. The linker places _HOME, _GSINIT and _GSFINAL
    behind _CODE, so all of them must end below DATA_LOC and the code limit. Behind the data the
    entries of both panes must fit, min_entries each, also below the work area of a CE-1600F."""
    areas = memory_layout(variant)
    data_start, data_end = areas.pop("_DATA")
    data_end = max(data_end, areas.pop("_INITIALIZED", (0, 0))[1])     # behind _DATA
    code_end = max(end for start, end in areas.values())
    if code_end > min(data_start, variant.code_limit):
        return f"code ends at &{code_end:04X}, above DATA_LOC &{data_start:04X} or &{variant.code_limit:04X}"
    entries_end = data_end + 2 * variant.min_entries * ENTRY_SIZE
    if entries_end > CE1600F_AREA:
        return (f"{variant.min_entries} entries per pane end at &{entries_end:04X}, "
                f"in the CE-1600F area from &{CE1600F_AREA:04X}")
    return None


def pytest_sessionstart(session):
    sources = [*PROJECT.glob("*.c"), *PROJECT.glob("*.h"), PROJECT / "Makefile"]
    for variant in VARIANTS.values():
        binary = variant.binary
        if not binary.exists() or any(s.stat().st_mtime > binary.stat().st_mtime for s in sources):
            pytest.exit(f"{binary.name} is missing or older than its sources: run make in projects/fbrowse", 1)
        error = layout_error(variant)
        if error:
            pytest.exit(f"{binary.name} memory layout: {error}. Adjust DATA_LOC in the Makefile", 1)


def pytest_configure(config):
    config.addinivalue_line("markers", "only(name): run the test for this variant of FB only")


def pytest_collection_modifyitems(config, items):
    """A test marked only(name) runs for that variant only."""
    for item in list(items):
        only = item.get_closest_marker("only")
        callspec = getattr(item, "callspec", None)
        if only and callspec and callspec.params.get("variant") not in only.args:
            items.remove(item)


@pytest.fixture(params=VARIANTS)
def variant(request):
    """Each test runs for each variant of FB."""
    return VARIANTS[request.param]


@pytest.fixture
def make_machine(make_machine, variant):
    """make_machine of the driver, for FBD with the RAM module in S1. The machine knows its variant
    for start()."""
    def make(**options):
        if variant.name == "FBD":
            options.setdefault("slot_1", S1_MODULE)
        machine = make_machine(**options)
        machine.variant = variant
        return machine
    return make


@pytest.fixture
def s3(tmp_path):
    """A fresh copy of the S3 template files for the host drive."""
    folder = tmp_path / "s3"
    shutil.copytree(S3_TEMPLATE, folder)
    return folder


@pytest.fixture
def floppy(tmp_path):
    """A copy of the formatted floppy of the emulator in use for the CE-1600F, so the original stays as it is."""
    from calcu_testkit import find_harness  # late: the plugin must be registered first

    disk = tmp_path / "formatted.floppy.yaml"
    shutil.copy(find_harness("c1600").layout().floppies / disk.name, disk)
    return disk


def format_s2(machine):
    return machine.type('INIT"S2:","F"').wait(3)


def copy_to_s2(machine, source, target):
    """Copies a file of S3 to S2 with BASIC COPY."""
    return machine.type(f'COPY"S3:{source}"TO"S2:{target}"').wait(2)


def menu_line(machine):
    """The menu line of the browse views: FBD has FLT on F6."""
    return " CPY DEL REN DEV ALL" + (" FLT" if machine.variant.name == "FBD" else "")


def start(machine):
    """Loads the variant of FB to its address and starts it."""
    machine.key("mode").type("NEW0").key("mode").wait(1)
    return machine.load(machine.variant.binary).type(f"CALL &{machine.variant.start:04X}").wait(2)


def screen(machine):
    """The four LCD lines as text, trailing blanks removed. The driver shows an inverted blank as
    the text \\xDB, here it is a blank again: inversion is checked with inverted()."""
    return [line.replace(r"\xDB", " ").rstrip() for line in machine.lcd]


def host_files(machine, folder):
    """The file names in a host folder, after the machine has run its pending steps.
    The driver runs steps at the next read only, so read the display first."""
    machine.lcd
    return sorted(path.name for path in folder.iterdir() if not path.name.startswith("."))


def host_bytes(machine, path):
    """The content of a host file, after the machine has run its pending steps (as host_files)."""
    machine.lcd
    return path.read_bytes()


def inverted(machine, x, y):
    """True if the character cell (x, y) is inverted: its bottom dot row is set."""
    rows = machine.display()["rows"]
    return all(rows[8 * y + 7][6 * x:6 * x + 6])


def cursor_at(machine, x, y):
    """True if the character cell (x, y) blinks, i.e. holds the cursor."""
    def cell():
        rows = machine.display()["rows"]
        return [tuple(rows[8 * y + r][6 * x:6 * x + 6]) for r in range(8)]

    seen = set()
    for _ in range(6):
        seen.add(tuple(cell()))
        machine.wait(0.15)
    return len(seen) > 1
