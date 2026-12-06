"""util/memory: sdkDetectVBanks on the card ram-512k in S2, 16 vBanks."""

from vbankcheck import check_all, detect

MACHINE = {"slot_2": "$emu/ram-512k.module.yaml"}
VBANKS = 16


def test_detect(agent):
    check_all(agent, VBANKS)


def test_detect_blank(agent):
    """all first bytes equal: the probe must still find the end"""
    assert detect(agent)[0] == VBANKS
