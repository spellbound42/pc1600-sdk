"""rom/ramdisk: INITMDSK refuses a RAM disk above 256 KB (16 pages)."""

import pytest

MACHINE = {"slot_2": "$emu/ram-1m.module.yaml"}


@pytest.mark.parametrize("user_pages,ok", [(0, False), (47, False), (48, True)])
def test_initmdsk_size_limit(agent, user_pages, ok):
    """[ROM] #3a,4AF6: pages - pages kept for user RAM > &10 gives CF = 1."""
    agent.call("INITMDSK", "BB", 2, user_pages)
    assert agent.ret_bool is ok
