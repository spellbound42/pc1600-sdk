"""util/lcd: screen lines written directly to the LCD, compared with LOADLCD of the ROM."""

import pytest

from calcu_testkit.session import MachineError
from sdkcall import CPU

SIZE = 156                                  # LCD_LINE_SIZE
DSPLPTR, LCDWK2 = 0xF05C, 0xF05E


def pattern(seed):
    """A screen line with distinct columns, also in the pieces of both drivers."""
    return bytes((seed * 37 + column * 11 + (column >> 3)) & 0xFF for column in range(SIZE))


def dots(agent):
    return agent.machine.display()["rows"]


def line_dots(agent, line):
    """The 8 dot rows of a text line, as bytes per column, b0 = top dot."""
    rows = dots(agent)[8 * line:8 * line + 8]
    return bytes(sum(int(rows[bit][column]) << bit for bit in range(8)) for column in range(SIZE))


def load(agent, name, line, data):
    agent.set_buf(data)
    agent.call(name, "B", line)


@pytest.mark.parametrize("line", range(4))
def test_line_as_loadlcd(agent, line):
    agent.call("CLS")
    load(agent, "LOADLCD", line, pattern(line))
    expected = dots(agent)
    agent.call("CLS")
    load(agent, "sdkLoadLcdLine", line, pattern(line))
    assert dots(agent) == expected


def test_line_dot_order(agent):
    """One byte per dot column from the left, b0 = top dot."""
    agent.call("CLS")
    load(agent, "sdkLoadLcdLine", 2, pattern(5))
    assert line_dots(agent, 2) == pattern(5)
    assert not any(line_dots(agent, 1)) and not any(line_dots(agent, 3))


def test_line_follows_the_start_line(agent):
    """After a scroll of the ROM the display start line is not 0; the line lands where LOADLCD puts it."""
    for _ in range(3):
        agent.call("UPSCRL")
    assert agent.peek(DSPLPTR)[0] != 0
    load(agent, "LOADLCD", 1, pattern(1))
    expected = dots(agent)
    agent.call("CLS")
    for _ in range(3):
        agent.call("UPSCRL")
    load(agent, "sdkLoadLcdLine", 1, pattern(1))
    assert dots(agent) == expected
    assert line_dots(agent, 1) == pattern(1)


def test_line_saved_by_savelcd(agent):
    load(agent, "sdkLoadLcdLine", 0, pattern(7))
    agent.set_buf(bytes(SIZE))
    agent.call("SAVELCD", "B", 0)
    assert agent.buf(SIZE) == pattern(7)


@pytest.mark.parametrize("value", [0x00, 0x03, 0xFD])
def test_line_restores_lcdwk2(agent, value):
    agent.poke(LCDWK2, bytes([value]))
    load(agent, "sdkLoadLcdLine", 0, pattern(0))
    assert agent.peek(LCDWK2)[0] == value


def set_screen(agent):
    agent.poke(agent.address("screen"), b"".join(pattern(line) for line in range(4)))


@pytest.mark.parametrize("mask", [0x0F, 0x05, 0x0A, 0x08, 0x06, 0x02, 0x00])
def test_screen_by_mask(agent, mask):
    set_screen(agent)
    agent.call("CLS")
    agent.call("sdkLoadLcd", "B", mask)
    for line in range(4):
        assert line_dots(agent, line) == (pattern(line) if mask & (1 << line) else bytes(SIZE))


def test_screen_keeps_lines_outside_the_mask(agent):
    set_screen(agent)
    load(agent, "LOADLCD", 1, bytes([0xFF]) * SIZE)
    agent.call("sdkLoadLcd", "B", 0x0D)
    assert line_dots(agent, 1) == bytes([0xFF]) * SIZE
    assert line_dots(agent, 3) == pattern(3)


@pytest.mark.parametrize("window", [0, 1])
def test_screen_locks_the_lcd_against_the_interrupt(agent, window):
    """LCDWK2_NO_IRQ is set while the lines are written: the 1/64 s interrupt samples it, more
    than 100 times in 128 screens. It is clear only in the short gaps between the lines."""
    set_screen(agent)
    agent.call("loadLcdRepeated", "BB", 128, window, timeout=30)
    locked = agent.peek(agent.address("locked"))[0]
    unlocked = agent.peek(agent.address("unlocked"))[0]
    assert locked + unlocked >= 64
    assert unlocked * 10 <= locked
    for line in range(4):
        assert line_dots(agent, line) == pattern(line)


# ── sdkLoadLcdWindow ───────────────────────────────────────────────────

BEFORE = bytes([0xA5]) * SIZE                # on the LCD before the window is written


def window(agent, mask, x, width, scrolls=0):
    """Writes the window over BEFORE, checks that its dots and only these change."""
    set_screen(agent)
    agent.call("CLS")
    for _ in range(scrolls):
        agent.call("UPSCRL")
    for line in range(4):
        load(agent, "LOADLCD", line, BEFORE)
    agent.call("sdkLoadLcdWindow", "BBB", mask, x, width)
    for line in range(4):
        expected = bytearray(BEFORE)
        if mask & (1 << line):
            expected[x:x + width] = pattern(line)[x:x + width]
        assert line_dots(agent, line) == bytes(expected), f"line {line}"


@pytest.mark.parametrize("x,width", [
    (0, 156), (0, 64), (64, 64), (128, 28),   # whole pieces of the drivers
    (10, 64), (92, 64), (60, 80), (1, 154),   # across their limits
    (63, 1), (64, 1), (127, 1), (128, 1), (155, 1), (0, 1), (63, 2), (127, 2),
    (20, 10), (70, 10), (130, 10), (50, 0)])
def test_window(agent, x, width):
    window(agent, 0x0F, x, width)


@pytest.mark.parametrize("mask", [0x01, 0x08, 0x05, 0x0A, 0x00])
def test_window_by_mask(agent, mask):
    window(agent, mask, 40, 100)


@pytest.mark.parametrize("scrolls", [1, 3, 5, 7])
def test_window_follows_the_start_line(agent, scrolls):
    window(agent, 0x0F, 40, 100, scrolls)
    assert agent.peek(DSPLPTR)[0] == scrolls


@pytest.mark.parametrize("value", [0x00, 0x03, 0xFD])
def test_window_restores_lcdwk2(agent, value):
    agent.poke(LCDWK2, bytes([value]))
    agent.call("sdkLoadLcdWindow", "BBB", 0x0F, 10, 64)
    assert agent.peek(LCDWK2)[0] == value


def test_window_is_faster_than_the_screen(agent):
    set_screen(agent)
    agent.call("sdkLoadLcd", "B", 0x0F)
    screen = agent.seconds
    agent.call("sdkLoadLcdWindow", "BBB", 0x0F, 10, 64)
    print(f"screen {1000 * screen:.2f} ms, window {1000 * agent.seconds:.2f} ms")
    assert agent.seconds < 0.85 * screen


def test_screen_is_faster_than_loadlcd(agent):
    set_screen(agent)
    load(agent, "LOADLCD", 0, pattern(0))
    rom = 4 * agent.seconds
    agent.call("sdkLoadLcd", "B", 0x0F)
    print(f"LOADLCD {1000 * rom:.2f} ms, sdkLoadLcd {1000 * agent.seconds:.2f} ms")
    assert agent.seconds < rom / 2


# ── the busy test ──────────────────────────────────────────────────────

IN_A, OUT_A = 0xDB, 0xD3                     # IN A,(n) and OUT (n),A
STATUS = {0x58: 0x59, 0x5A: 0x59, 0x54: 0x55, 0x56: 0x55}      # port written -> status port, driver I and II
WRITES = {"sdkLoadLcdLine": 6, "sdkLoadLcdWindow": 4, "_sdkOutLcd1": 1, "_sdkOutLcd2": 1, "_sdkOutLcdBoth": 2}


@pytest.fixture
def paused(agent):
    """A call that does not return leaves the machine running."""
    yield
    agent.machine.send("pause")


@pytest.mark.parametrize("busy", [False, True])
@pytest.mark.parametrize("writer,number", [(name, n) for name, count in WRITES.items() for n in range(count)])
def test_write_waits_for_its_driver(agent, paused, writer, number, busy):
    """The emulator takes a byte while the driver is busy, the LCD would lose it. So the status read before
    a write is replaced by a fixed value: the write is reached only if the driver is ready."""
    set_screen(agent)
    start = agent.address(writer)
    code = agent.peek(start, min(a for a in agent.symbols.values() if a > start) - start)
    ports = [(n, code[n], code[n + 1]) for n in range(len(code) - 1)
             if code[n] == OUT_A and code[n + 1] in STATUS or code[n] == IN_A and code[n + 1] in STATUS.values()]
    writes = [n for n, port in enumerate(ports) if port[1] == OUT_A]
    assert len(writes) == WRITES[writer]
    write = writes[number]
    assert ports[write - 1][1:] == (IN_A, STATUS[ports[write][2]])     # its own driver, right before the write
    agent.poke(start + ports[write - 1][0], bytes([0x3E, 0x80 if busy else 0x00]))     # LD A,n
    if writer in ("sdkLoadLcdLine", "_sdkOutLcdBoth"):
        agent._post("sdkLoadLcd", "B", 0x0F)
    else:
        agent._post("sdkLoadLcdWindow", "BBB", 0x0F, 10, 140)
    if busy:
        with pytest.raises(MachineError, match="did not reach"):
            agent.machine.run_to(CPU, start + ports[write][0], 0.2)
    else:
        agent.machine.run_to(CPU, start + ports[write][0], 0.2)
