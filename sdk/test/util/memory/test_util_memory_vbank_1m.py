"""util/memory: sdkDetectVBanks on the card ram-1m in S2, 32 vBanks."""

from vbankcheck import check_all, detect

MACHINE = {"slot_2": "$emu/ram-1m.module.yaml"}
VBANKS = 32


def test_detect(agent):
    check_all(agent, VBANKS)


def test_detect_interrupts_off(agent):
    """the interrupt state of the caller is kept"""
    assert detect(agent, interrupts_off=True) == (VBANKS, 2, 0)


def test_detect_blank(agent):
    """all first bytes equal: the probe must still find the end"""
    assert detect(agent)[0] == VBANKS
