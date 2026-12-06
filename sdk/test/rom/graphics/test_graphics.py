"""rom/graphics: dots, lines, boxes, graphics cursor, graphic print."""

import struct

import pytest

X1POS, DOTSOP, LINPTN = 0xF08E, 0xF096, 0xF097
SET, RESET, INVERT = 0x00, 0x01, 0x02
SOLID = 0xFFFF
CR = 0x0D


def lit(agent):
    rows = agent.machine.display()["rows"]
    return {(x, y) for y, row in enumerate(rows) for x, v in enumerate(row) if v}


@pytest.fixture
def clear(agent):
    agent.call("CLS")
    assert not lit(agent)
    return agent


def dot(agent, x, y, op=SET):
    agent.call("DOTSET", "hhB", x, y, op)


def gpos(agent):
    agent.call("GCRSRPOS")
    return struct.unpack("<hh", agent._ret()[:4])


# ── DOTSET, DOTREAD ────────────────────────────────────────────────────

@pytest.mark.parametrize("x,y", [(0, 0), (155, 0), (0, 31), (155, 31), (77, 16)])
def test_dotset_dotread(clear, x, y):
    agent = clear
    dot(agent, x, y)
    assert lit(agent) == {(x, y)}
    agent.call("DOTREAD", "hh", x, y)
    assert agent.ret_bool


def test_dotset_reset_invert(clear):
    agent = clear
    dot(agent, 5, 5)
    dot(agent, 5, 5, RESET)
    assert not lit(agent)
    dot(agent, 6, 6, INVERT)
    assert lit(agent) == {(6, 6)}
    dot(agent, 6, 6, INVERT)
    assert not lit(agent)


def test_dotset_takes_a(clear):
    """[RESOLVED] TR p.19: DOTSOP, SH B5 p.20: A. #6,8D4E stores A in DOTSOP."""
    agent = clear
    agent.call("DOTSET_RAW", "hhBB", 3, 4, SET, RESET)      # DOTSOP set, A reset
    assert not lit(agent)
    agent.call("DOTSET_RAW", "hhBB", 3, 4, RESET, SET)      # DOTSOP reset, A set
    assert lit(agent) == {(3, 4)}
    assert agent.peek(DOTSOP)[0] == SET


@pytest.mark.parametrize("x,y", [(-1, 0), (240, 0), (0, -1), (0, 32), (-32768, 32767)])
def test_dot_out_of_range(clear, x, y):
    agent = clear
    dot(agent, x, y)
    assert not lit(agent)
    agent.call("DOTREAD", "hh", x, y)
    assert not agent.ret_bool


@pytest.mark.parametrize("x", [156, 200, 239])
def test_dot_invisible(clear, x):
    """[RESOLVED] TR p.20: nothing outside X 0-155. #6,8EB5 checks X < &F0: X 156-239 go to the
    invisible part of the LCD RAM and DOTREAD reads them back."""
    agent = clear
    dot(agent, x, 5)
    assert not lit(agent)
    agent.call("DOTREAD", "hh", x, 5)
    assert agent.ret_bool


def test_dotread_off(clear):
    clear.call("DOTREAD", "hh", 10, 10)
    assert not clear.ret_bool


# ── LINE, BOX ──────────────────────────────────────────────────────────

def test_line(clear):
    agent = clear
    agent.call("LINE", "hhhhHB", 0, 3, 10, 3, SOLID, SET)
    assert lit(agent) == {(x, 3) for x in range(11)}
    assert struct.unpack("<hh", agent.peek(X1POS, 4)) == (10, 3)      # X1POS, Y1POS = end


def test_line_vertical_reversed(clear):
    agent = clear
    agent.call("LINE", "hhhhHB", 20, 31, 20, 0, SOLID, SET)
    assert lit(agent) == {(20, y) for y in range(32)}


def test_line_diagonal(clear):
    agent = clear
    agent.call("LINE", "hhhhHB", 0, 0, 7, 7, SOLID, SET)
    assert lit(agent) == {(i, i) for i in range(8)}


def test_line_pattern(clear):
    agent = clear
    agent.call("LINE", "hhhhHB", 0, 0, 10, 0, 0xAAAA, SET)
    assert lit(agent) == {(x, 0) for x in range(0, 11, 2)}
    assert agent.peek(LINPTN, 2) == bytes([0x55, 0x55])               # rotated by 11


def test_line_clipped(clear):
    agent = clear
    agent.call("LINE", "hhhhHB", -5, 1, 5, 1, SOLID, SET)
    assert lit(agent) == {(x, 1) for x in range(6)}


def test_line_invert(clear):
    agent = clear
    agent.call("LINE", "hhhhHB", 0, 0, 5, 0, SOLID, SET)
    agent.call("LINE", "hhhhHB", 3, 0, 8, 0, SOLID, INVERT)
    assert lit(agent) == {(x, 0) for x in (0, 1, 2, 6, 7, 8)}


def test_box(clear):
    agent = clear
    agent.call("BOX", "hhhhHB", 2, 2, 5, 4, SOLID, SET)
    assert lit(agent) == {(x, y) for x in range(2, 6) for y in range(2, 5)}


def test_box_reset(clear):
    agent = clear
    agent.call("BOX", "hhhhHB", 0, 0, 9, 9, SOLID, SET)
    agent.call("BOX", "hhhhHB", 1, 1, 8, 8, SOLID, RESET)
    box = {(x, y) for x in range(10) for y in range(10)}
    inner = {(x, y) for x in range(1, 9) for y in range(1, 9)}
    assert lit(agent) == box - inner


def test_box_clipped(clear):
    agent = clear
    agent.call("BOX", "hhhhHB", 150, 28, 160, 40, SOLID, SET)
    assert lit(agent) == {(x, y) for x in range(150, 156) for y in range(28, 32)}


# ── graphics cursor, graphic print ─────────────────────────────────────

@pytest.mark.parametrize("x,y", [(0, 0), (155, 31), (-6, -8), (1000, -1000)])
def test_gcrsrset_gcrsrpos(agent, x, y):
    agent.call("GCRSRSET", "hh", x, y)
    assert gpos(agent) == (x, y)


def test_prtgchr_like_text(clear):
    """A character at graphics cursor (0,0) has the dots of text cell (0,0), PRTANK after CRSRSET(0,0)."""
    agent = clear
    agent.call("PRTANK", "B", ord("A"))
    text = lit(agent)
    agent.call("CLS")
    agent.call("GCRSRSET", "hh", 0, 0)
    agent.call("PRTGCHR", "BB", ord("A"), SET)
    assert text and lit(agent) == text
    assert gpos(agent) == (6, 0)


def test_prtgchr_any_position(clear):
    agent = clear
    agent.call("GCRSRSET", "hh", 0, 0)
    agent.call("PRTGCHR", "BB", ord("A"), SET)
    at_origin = lit(agent)
    agent.call("CLS")
    agent.call("GCRSRSET", "hh", 13, 7)
    agent.call("PRTGCHR", "BB", ord("A"), SET)
    assert lit(agent) == {(x + 13, y + 7) for x, y in at_origin}


def test_prtgstr(clear):
    agent = clear
    agent.set_buf(b"AB\rC")
    agent.call("GCRSRSET", "hh", 0, 0)
    agent.call("PRTGSTR", "BB", CR, SET)
    assert agent.ret_word == agent.buf_address + 2                    # last + 1: the end code
    assert gpos(agent) == (12, 0)
    assert max(x for x, _ in lit(agent)) < 12


def test_prtgstr0(clear):
    agent = clear
    agent.set_buf(b"ABC\0")
    agent.call("GCRSRSET", "hh", 0, 8)
    agent.call("PRTGSTR0")
    assert gpos(agent) == (18, 8)
    assert {y for _, y in lit(agent)} <= set(range(8, 16))


def test_prtgptn_gptnread(clear):
    agent = clear
    agent.call("GCRSRSET", "hh", 10, 8)
    agent.call("PRTGPTN", "BB", 0x81, SET)
    assert lit(agent) == {(10, 8), (10, 15)}                          # b0 at the top, downward
    assert gpos(agent) == (11, 8)
    agent.call("GCRSRSET", "hh", 10, 8)
    agent.call("GPTNREAD")
    assert agent.ret_byte == 0x81


def test_gptnread_off_screen(clear):
    agent = clear
    agent.call("BOX", "hhhhHB", 0, 0, 155, 31, SOLID, SET)
    agent.call("GCRSRSET", "hh", 200, 0)
    agent.call("GPTNREAD")
    assert agent.ret_byte == 0x00
    agent.call("GCRSRSET", "hh", 0, -4)                               # rows -4..3: only b4-b7 on screen
    agent.call("GPTNREAD")
    assert agent.ret_byte == 0xF0
