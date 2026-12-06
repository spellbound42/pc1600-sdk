"""util/input: waiting for key state, release, a key of a set and Y/N answers."""

import pytest

KEY_NONE, KEY_BREAK = 0x00, 0x0E
ANSWER_NO, ANSWER_YES, ANSWER_BREAK = 0, 1, 2
KEYWK1 = 0xF07C                          # b0 OFF flag, cleared by BREAKRESET
SCAN = 0.1                               # machine time for the key interrupt (1/64 s) to see a key


@pytest.fixture(autouse=True)
def paused(agent):
    """A call that does not return leaves the machine running."""
    yield
    agent.machine.send("pause")


def wait(agent, seconds=SCAN):
    agent.machine.send(f"wait {seconds}s")


def down(agent, key):
    agent.machine.send(f"key-down {key}")
    wait(agent)


def up(agent, key):
    agent.machine.send(f"key-up {key}")
    wait(agent)


def start(agent, name, fmt="", *args):
    """Starts a waiting call and lets it pass its first sdkWaitKeyRelease."""
    if name == "sdkWaitKeyPress" and not fmt:
        fmt, args = "B", (0,)                                 # NULL: any key
    agent.start_call(name, fmt, *args)
    wait(agent, 0.3)


def waiting(agent):
    """TRUE while the started call has not returned."""
    return agent.calls == agent._before


def press_break(agent):
    """BREAK pressed and released while the agent is idle: the latch is set."""
    agent.machine.send("key-down break")
    agent.idle(SCAN)
    agent.machine.send("key-up break")
    agent.idle(SCAN)


def latch(agent):
    agent.call("BREAKCHK")
    return agent.ret_bool


# ── sdkWaitKeyRelease ──────────────────────────────────────────────────

def test_release_no_key(agent):
    agent.call("sdkWaitKeyRelease")


def test_release_waits_while_a_key_is_down(agent):
    agent.machine.send("key-down a")
    agent.idle(SCAN)
    agent.start_call("sdkWaitKeyRelease")
    wait(agent, 0.3)
    assert waiting(agent)
    agent.machine.send("key-up a")
    agent.finish_call()


def test_release_clears_the_break_latch(agent):
    press_break(agent)
    assert latch(agent)
    agent.poke(KEYWK1, bytes([agent.peek(KEYWK1)[0] | 0x01]))
    agent.call("sdkWaitKeyRelease")
    assert not latch(agent)
    assert not agent.peek(KEYWK1)[0] & 0x01                   # BREAKRESET clears the OFF flag


def test_release_clears_the_key_buffer(agent):
    agent.set_buf(b"AB")
    agent.call("KBUFSET", "B", 2)
    agent.call("sdkWaitKeyRelease")
    agent.call("KEYGETR")
    assert agent.ret_byte == KEY_NONE


# ── sdkWaitKeyPress ────────────────────────────────────────────────────

def test_press_returns_while_the_key_is_down(agent):
    start(agent, "sdkWaitKeyPress")
    assert waiting(agent)
    down(agent, "b")
    assert not waiting(agent)                                 # returned before the release
    agent.finish_call()
    assert agent.ret_byte == 0x42
    agent.machine.send("key-up b")


def test_press_waits_for_the_release_first(agent):
    """A key held at the call, such as ENTER of the CALL, does not count."""
    agent.machine.send("key-down a")
    agent.idle(SCAN)
    start(agent, "sdkWaitKeyPress")
    assert waiting(agent)
    up(agent, "a")
    wait(agent, 0.3)
    assert waiting(agent)                                     # the release is no key
    down(agent, "c")
    agent.finish_call()
    assert agent.ret_byte == 0x43
    agent.machine.send("key-up c")


def test_press_ignores_a_key_typed_ahead(agent):
    agent.set_buf(b"Y")
    agent.call("KBUFSET", "B", 1)
    start(agent, "sdkWaitKeyPress")
    assert waiting(agent)
    down(agent, "n")
    agent.finish_call()
    assert agent.ret_byte == ord("N")
    agent.machine.send("key-up n")


def test_press_break(agent):
    start(agent, "sdkWaitKeyPress")
    down(agent, "break")
    agent.finish_call()
    assert agent.ret_byte == KEY_BREAK
    agent.machine.send("key-up break")


# ── sdkWaitKeyPress with a set of keys ─────────────────────────────────

def start_in(agent, keys):
    agent.set_buf(bytes(keys) + b"\0")
    start(agent, "sdkWaitKeyPress", "B", 1)


def test_press_in_ignores_other_keys(agent):
    start_in(agent, b"12")
    for key in ("a", "3", "enter"):
        down(agent, key)
        up(agent, key)
        assert waiting(agent)
    down(agent, "2")
    agent.finish_call()
    assert agent.ret_byte == ord("2")
    agent.machine.send("key-up 2")


def test_press_in_break(agent):
    start_in(agent, [ord("Q"), KEY_BREAK])
    down(agent, "break")
    agent.finish_call()
    assert agent.ret_byte == KEY_BREAK
    agent.machine.send("key-up break")


# ── sdkAskYesNo ────────────────────────────────────────────────────────

@pytest.mark.parametrize("key,answer", [("y", ANSWER_YES), ("n", ANSWER_NO), ("break", ANSWER_BREAK)])
def test_ask(agent, key, answer):
    """The answer comes on key down. sdkWaitKeyRelease after it leaves no BREAK latch."""
    start(agent, "sdkAskYesNo")
    down(agent, key)
    assert not waiting(agent)                                 # returned before the release
    agent.finish_call()
    assert agent.ret_byte == answer
    agent.machine.send(f"key-up {key}")
    agent.call("sdkWaitKeyRelease")
    assert not latch(agent)


def test_ask_ignores_other_keys(agent):
    start(agent, "sdkAskYesNo")
    for key in ("a", "enter", "1", "space"):
        down(agent, key)
        up(agent, key)
        assert waiting(agent)
    down(agent, "y")
    agent.finish_call()
    assert agent.ret_byte == ANSWER_YES
    agent.machine.send("key-up y")


def test_ask_ignores_a_key_typed_ahead(agent):
    agent.set_buf(b"Y")
    agent.call("KBUFSET", "B", 1)
    start(agent, "sdkAskYesNo")
    assert waiting(agent)
    down(agent, "n")
    agent.finish_call()
    assert agent.ret_byte == ANSWER_NO
    agent.machine.send("key-up n")


def test_ask_held_answer_does_not_answer_again(agent):
    """Two questions in a row: the key of the first answer, still down, does not answer the second."""
    start(agent, "sdkAskYesNo")
    down(agent, "y")
    agent.finish_call()
    start(agent, "sdkAskYesNo")
    assert waiting(agent)
    up(agent, "y")
    wait(agent, 0.3)
    assert waiting(agent)
    down(agent, "n")
    agent.finish_call()
    assert agent.ret_byte == ANSWER_NO
    agent.machine.send("key-up n")
