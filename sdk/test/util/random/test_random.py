"""util/random: the numbers that follow from a seed."""

import pytest

from objects import Numbers

SEEDS = [0, 1, 0x1600, 0x7FFF, 0x8000, 0xFFFF]


def numbers(seed, count=256):
    """What the generator gives."""
    generator = Numbers(seed)
    return bytes(generator() for _ in range(count))


def fill(agent):
    return agent.call("fill").buf()


@pytest.mark.parametrize("seed", SEEDS)
def test_numbers_of_a_seed(agent, seed):
    agent.call("sdkSetRandomSeed", "H", seed)
    assert fill(agent) == numbers(seed)


def test_one_by_one(agent):
    agent.call("sdkSetRandomSeed", "H", 0x1600)
    assert bytes(agent.call("sdkRandomByte").ret_byte for _ in range(20)) == numbers(0x1600, 20)


def test_without_a_seed(agent):
    assert fill(agent) == numbers(1)


def test_seed_0_counts_as_1(agent):
    agent.call("sdkSetRandomSeed", "H", 0)
    assert fill(agent) == numbers(1)


def test_same_seed_begins_anew(agent):
    agent.call("sdkSetRandomSeed", "H", 4711)
    first = fill(agent)
    assert fill(agent) != first
    agent.call("sdkSetRandomSeed", "H", 4711)
    assert fill(agent) == first


def test_all_states_before_the_first_comes_again(agent):
    """65535 states. A shorter period would divide one of the counts before."""
    state = lambda: int.from_bytes(agent.peek(agent.address("_sdkRandomSeed"), 2), "little")
    agent.call("sdkSetRandomSeed", "H", 0x1600)
    before = 0
    for count in (65535 // 257, 65535 // 17, 65535 // 5, 65535 // 3, 65535):
        agent.call("skip", "H", count - before, timeout=20)
        before = count
        assert (state() == 0x1600) == (count == 65535), count
