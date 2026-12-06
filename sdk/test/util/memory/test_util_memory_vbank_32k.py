"""util/memory: sdkDetectVBanks on the CE-1600M in S2, no vertical banking."""

from vbankcheck import check_all

MACHINE = {"slot_2": "CE-1600M"}


def test_detect_no_vertical_banking(agent):
    check_all(agent, 1)
