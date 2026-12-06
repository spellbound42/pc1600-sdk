"""SRAMTEST in the emulator. Run: python3 -m pytest projects/sramtest -n auto

The card is a model without faults, so this proves the program, not a module.
"""

from pathlib import Path

import pytest

SRAMTEST = Path(__file__).resolve().parent / "SRAMTEST.BIN"


def start(machine):
    machine.key("mode").type("NEW0").key("mode").wait(1)
    return machine.load(SRAMTEST).type("CALL &D000").wait()


@pytest.mark.parametrize(
    "card,capacity",
    [("CE-1600M", 32), ("$emu/ram-256k.module.yaml", 256), ("$emu/ram-512k.module.yaml", 512),
     ("$emu/ram-1m.module.yaml", 1024)],
)
def test_module_passes(make_machine, card, capacity):
    machine = start(make_machine(slot_2=card))
    assert [line.strip() for line in machine.lcd[:3]] == [
        f"Capacity {capacity}KB",
        "Address lines OK",
        "All cells OK",
    ]


def test_no_module(make_machine):
    assert start(make_machine()).lcd[0] == "No writable RAM in S2"


def test_module_content_stays(make_machine):
    machine = make_machine(slot_2="$emu/ram-256k.module.yaml")
    machine.type('INIT"S2:","F"').wait(3).key("cl")
    before = machine.card(2)
    assert any(before)
    assert start(machine).card(2) == before
