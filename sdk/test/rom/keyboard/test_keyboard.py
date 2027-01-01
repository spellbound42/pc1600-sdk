"""rom/keyboard: key buffer, waiting input, keys held during a call, BREAK, key state."""

from contextlib import contextmanager

import pytest

KEY_NONE, KEY_BREAK = 0x00, 0x0E
CURUD_DOWN, CURUD_UP = 0x80, 0x40
KEYCDB, KEYCDA = 0xF11F, 0xF120          # key code table: bank, address
SCAN = 0.1                               # machine time for the key interrupt (1/64 s) to see a key


@contextmanager
def held(agent, key):
    """key down while the block runs; the idle agent runs first so that the interrupt sees it."""
    agent.machine.send(f"key-down {key}")
    agent.idle(SCAN)
    try:
        yield
    finally:
        agent.machine.send(f"key-up {key}")
        agent.idle(SCAN)


def kbufset(agent, codes):
    agent.set_buf(bytes(codes))
    agent.call("KBUFSET", "B", len(codes))


def get(agent, name):
    agent.call(name)
    return agent.ret_byte


# ── key buffer ─────────────────────────────────────────────────────────

def test_kbufset_and_keygetr(agent):
    kbufset(agent, b"AB1")
    assert [get(agent, "KEYGETR") for _ in range(4)] == [0x41, 0x42, 0x31, KEY_NONE]


def test_keygetnd_leaves_the_buffer(agent):
    kbufset(agent, b"XY")
    assert get(agent, "KEYGETND") == 0x58
    assert get(agent, "KEYGETND") == 0x58
    assert get(agent, "KEYGETR") == 0x58


def test_empty_buffer(agent):
    kbufset(agent, b"AB")
    agent.call("KBUFSET", "B", 0)               # count 0 only clears
    assert get(agent, "KEYGETND") == KEY_NONE
    assert get(agent, "KEYGETR") == KEY_NONE


def test_keyget_from_the_buffer(agent):
    kbufset(agent, b"Q")
    assert get(agent, "KEYGET") == 0x51


def test_keyget_waits_for_a_key(agent):
    agent.start_call("KEYGET")
    agent.machine.send("wait 0.5s")
    calls = agent.calls
    agent.machine.send("key b")
    agent.finish_call()
    assert agent.ret_byte == 0x42
    assert agent.calls == calls + 1             # it was still waiting before the key


KEYWK2 = 0xF07A                          # b4 forced return of KEYGET, b2 KEYGET waits


def test_keyget_forced_return(agent):
    """[ROM] #6,92B3: KEYGET returns with CF = 1 when b4 of &F07A is set during the wait, which the
    default ALARM$ handler #0,0FC3 does. Set here as the handler sets it."""
    agent.start_call("KEYGET")
    agent.machine.send("wait 0.2s")
    assert agent.peek(KEYWK2)[0] & 0x04                 # waiting
    agent.machine.send("pause")
    agent.poke(KEYWK2, bytes([agent.peek(KEYWK2)[0] | 0x10]))
    agent.machine.send("resume")
    agent.finish_call()
    assert agent.ret_byte == KEY_NONE
    assert not agent.peek(KEYWK2)[0] & 0x04


# ── keys held during a call ────────────────────────────────────────────

def test_keydirect(agent):
    assert get(agent, "KEYDIRECT") == KEY_NONE
    with held(agent, "a"):
        assert get(agent, "KEYDIRECT") == 0x41


def test_keydirect_clears_the_buffer(agent):
    kbufset(agent, b"AB")
    agent.call("KEYDIRECT")
    assert get(agent, "KEYGETR") == KEY_NONE


@pytest.mark.parametrize("key,strobe,bit", [("a", 6, 0x08), ("1", 2, 0x01), ("enter", 3, 0x80)])
def test_keystrb(agent, key, strobe, bit):
    agent.call("KEYSTRB", "B", strobe)
    assert agent.ret_byte & bit                 # 1 = not pressed
    with held(agent, key):
        agent.call("KEYSTRB", "B", strobe)
        assert agent.ret_byte & bit == 0


# Key IDs of the emulator in the order of matrix in stub.c
KEYMTX = """
0 1 2 3 4 5 6 7 8 9 a b c d e f g h i j k l m n o p q r s t u v w x y z . + - * / = ( ) space
enter left right up down rsv f1 f2 f3 f4 f5 f6 bs cl mode def rcl shift sml kbii ctrl off break
""".split()


def matrix(agent, key):
    strobe, bit = agent.peek(agent.address("matrix") + 2 * KEYMTX.index(key), 2)
    return strobe, bit


@pytest.mark.parametrize("key", [key for key in KEYMTX if key != "off"])
def test_keymtx_names_the_key(agent, key):
    """The key, and only this key, is down at its strobe and bit."""
    strobe, bit = matrix(agent, key)
    agent.call("KEYSTRB", "B", strobe)
    assert agent.ret_byte & bit
    with held(agent, key):
        agent.call("KEYSTRB", "B", strobe)
        assert agent.ret_byte & bit == 0
        assert agent.ret_byte | bit == 0xFF


def test_keymtx_off(agent):
    """Not pressed here, it turns the computer off. No other key has its place."""
    places = [matrix(agent, key) for key in KEYMTX]
    assert matrix(agent, "off") == (1, 0x04)
    assert len(set(places)) == len(places)


def test_keymtx_break_with_another_key(agent):
    strobe, bit = matrix(agent, "break")
    with held(agent, "space"), held(agent, "break"):
        agent.call("KEYSTRB", "B", strobe)
        assert agent.ret_byte & bit == 0


@pytest.mark.parametrize("key,result", [(None, 0), ("up", CURUD_UP), ("down", CURUD_DOWN)])
def test_curudchk(agent, key, result):
    if key is None:
        assert get(agent, "CURUDCHK") == result
    else:
        with held(agent, key):
            assert get(agent, "CURUDCHK") == result


# ── BREAK ──────────────────────────────────────────────────────────────

def test_breakchk_and_breakreset(agent):
    agent.call("BREAKCHK")
    assert agent.ret_bool is False
    with held(agent, "break"):
        pass
    agent.call("BREAKCHK")
    assert agent.ret_bool is True               # set after the release
    agent.call("BREAKCHK")
    assert agent.ret_bool is True               # the latch stays
    agent.call("BREAKRESET")
    agent.call("BREAKCHK")
    assert agent.ret_bool is False


# ── key state, source, tables ──────────────────────────────────────────

KEYAUX_FLAGS = 0xF07B                    # [ROM] #6,941E: b3 RS-232C, b0 sub-CPU


@pytest.mark.parametrize("source,ok,flags", [
    (0x00, True, 0x00),                  # main keyboard
    (0x02, True, 0x08),                  # RS-232C
    (0x01, False, 0x00),                 # sub-CPU: CF = 1 from #6,A798 in the emulator
])
def test_keyaux(agent, source, ok, flags):
    agent.call("KEYAUX", "B", source)
    assert agent.ret_bool is ok
    assert agent.peek(KEYAUX_FLAGS)[0] & 0x09 == flags


@pytest.mark.parametrize("stat", [0x00, 0x01, 0x05, 0x07])
def test_keystatset_keystatread(agent, stat):
    agent.call("KEYSTATSET", "B", stat)
    assert get(agent, "KEYSTATREAD") & 0x07 == stat


def test_keynorm(agent):
    normal = agent.peek(KEYCDB, 3)
    agent.poke(KEYCDB, bytes([0x01, 0x34, 0x92]))
    agent.call("KEYNORM")
    assert agent.peek(KEYCDB, 3) == normal


def test_offchk(agent):
    agent.call("OFFCHK")
    assert agent.ret_bool is False
    with held(agent, "off"):
        agent.call("OFFCHK")
        assert agent.ret_bool is True
