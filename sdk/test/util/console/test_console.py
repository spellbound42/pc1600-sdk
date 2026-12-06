"""util/console: sdkClearScreen, sdkNewLine, sdkPrintLine, putchar for <stdio.h>."""

import pytest

IN = 128                                    # text offset in buf, see stub.c
WIDTH = 26


def rows(agent):
    return [row.rstrip() for row in agent.machine.lcd]


def cursor(agent):
    agent.call("CRSRPOS")
    return agent.ret_word >> 8, agent.ret_word & 0xFF


def text(agent, value):
    agent.set_buf(value.encode() + b"\0", IN)


def put(agent, x, y, value):
    agent.call("CRSRSET", "BB", x, y)
    text(agent, value)
    agent.call("PRTASTR0")


@pytest.fixture
def screen(agent):
    agent.call("sdkClearScreen")
    for y in range(4):
        put(agent, 0, y, f"LINE{y}")
    return agent


def test_clear_screen(screen):
    agent = screen
    agent.call("CRSRSET", "BB", 5, 2)
    agent.call("sdkClearScreen")
    assert rows(agent) == [""] * 4
    assert sum(map(sum, agent.machine.display()["rows"])) == 0
    assert cursor(agent) == (0, 0)


@pytest.mark.parametrize("y", [0, 1, 2])
def test_nl(screen, y):
    agent = screen
    agent.call("CRSRSET", "BB", 7, y)
    agent.call("sdkNewLine")
    assert cursor(agent) == (0, y + 1)
    assert rows(agent) == ["LINE0", "LINE1", "LINE2", "LINE3"]


def test_nl_scrolls_in_the_last_line(screen):
    agent = screen
    agent.call("CRSRSET", "BB", 7, 3)
    agent.call("sdkNewLine")
    assert cursor(agent) == (0, 3)
    assert rows(agent) == ["LINE1", "LINE2", "LINE3", ""]


@pytest.mark.parametrize("y", [0, 3])
def test_print_line(screen, y):
    agent = screen
    agent.call("CRSRSET", "BB", 10, 1)
    text(agent, "HELLO")
    agent.call("sdkPrintLine", "B", y)
    expected = ["LINE0", "LINE1", "LINE2", "LINE3"]
    expected[y] = "HELLO"
    assert rows(agent) == expected                          # old text of the line is gone
    assert cursor(agent) == (5, y)


def test_print_line_clears_a_long_line(screen):
    agent = screen
    put(agent, 0, 2, "X" * WIDTH)
    text(agent, "AB")
    agent.call("sdkPrintLine", "B", 2)
    assert rows(agent)[2] == "AB"


def test_print_line_empty(screen):
    agent = screen
    text(agent, "")
    agent.call("sdkPrintLine", "B", 1)
    assert rows(agent)[1] == ""
    assert cursor(agent) == (0, 1)


def test_print_line_right_most_column(screen):
    """The right most column ends the text as in PRTASTR: no wrap into the next line."""
    agent = screen
    text(agent, "A" * (WIDTH + 4))
    agent.call("sdkPrintLine", "B", 1)
    assert rows(agent)[1] == "A" * WIDTH
    assert rows(agent)[2] == "LINE2"


def test_putchar(agent):
    agent.call("sdkClearScreen")
    agent.call("putchar", "H", ord("A"))
    assert agent.ret_word == ord("A")
    assert rows(agent)[0] == "A"
    assert cursor(agent) == (1, 0)


def test_putchar_newline(agent):
    agent.call("sdkClearScreen")
    agent.call("putchar", "H", ord("A"))
    agent.call("putchar", "H", ord("\n"))
    assert agent.ret_word == ord("\n")
    assert cursor(agent) == (0, 1)
    assert rows(agent) == ["A", "", "", ""]


def test_putchar_right_most_column(agent):
    """The right most column ends the line as in PRTASTR: no overwrite, no wrap."""
    agent.call("sdkClearScreen")
    text(agent, "A" * (WIDTH - 2) + "BCDEF")
    agent.call("printf_s")
    assert rows(agent)[0] == "<" + "A" * (WIDTH - 2) + "B"
    agent.call("putchar", "H", ord("\n"))
    agent.call("putchar", "H", ord("X"))
    assert rows(agent)[:2] == ["<" + "A" * (WIDTH - 2) + "B", "X"]


def test_putchar_right_most_column_new_position(agent):
    """A new cursor position ends the clipping."""
    agent.call("sdkClearScreen")
    text(agent, "A" * (WIDTH + 2))
    agent.call("printf_s")
    agent.call("CRSRSET", "BB", 0, 2)
    agent.call("putchar", "H", ord("X"))
    assert rows(agent)[2] == "X"
    assert cursor(agent) == (1, 2)


def test_puts(agent):
    agent.call("sdkClearScreen")
    text(agent, "HI")
    agent.call("puts")
    assert rows(agent)[0] == "HI"
    assert cursor(agent) == (0, 1)                          # puts adds '\n'


@pytest.mark.parametrize("value", ["HELLO", ""])
def test_printf_string(agent, value):
    agent.call("sdkClearScreen")
    text(agent, value)
    agent.call("printf_s")
    assert rows(agent)[0] == f"<{value}>"
    assert cursor(agent) == (len(value) + 2, 0)


def test_printf_scrolls(agent):
    agent.call("sdkClearScreen")
    for n in range(5):
        agent.call("printf", "H", n)
    assert rows(agent) == ["N=2", "N=3", "N=4", ""]          # the last '\n' scrolls as well
    assert cursor(agent) == (0, 3)
