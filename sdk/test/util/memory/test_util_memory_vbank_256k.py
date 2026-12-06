"""util/memory: sdkDetectVBanks on the card ram-256k in S2, 8 vBanks."""

from vbankcheck import check_all, detect

MACHINE = {"slot_2": "$emu/ram-256k.module.yaml"}
VBANKS = 8


def test_detect(agent):
    check_all(agent, VBANKS)


def test_detect_blank(agent):
    """all first bytes equal: the probe must still find the end"""
    assert detect(agent)[0] == VBANKS
