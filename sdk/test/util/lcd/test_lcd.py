"""util/lcd: screen lines written directly to the LCD, compared with LOADLCD of the ROM."""

import pytest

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


def test_screen_locks_the_lcd_against_the_interrupt(agent):
    """LCDWK2_NO_IRQ is set while the lines are written: the 1/64 s interrupt samples it, about
    100 times in 64 screens. It is clear only in the short gaps between the lines."""
    set_screen(agent)
    agent.call("loadLcdRepeated", "B", 64, timeout=30)
    locked = agent.peek(agent.address("locked"))[0]
    unlocked = agent.peek(agent.address("unlocked"))[0]
    assert locked + unlocked >= 64
    assert unlocked * 10 <= locked
    for line in range(4):
        assert line_dots(agent, line) == pattern(line)
