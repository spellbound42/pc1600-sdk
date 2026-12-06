"""rom/display: text, cursor, screen, status symbols and character set."""

import struct

import pytest

IN = 128                                    # string offset in buf, see stub.c
CRSRY, CRSRX, CRSRT = 0xF05F, 0xF060, 0xF067
LCDWK1, UPACGA, UPACGB = 0xF05D, 0xF064, 0xF066
SMBL_RAM = {0: 0xF64E, 1: 0xF64F, 2: 0xF3C6}
LINES = ["LINE0", "LINE1", "LINE2", "LINE3"]


# ── helpers ────────────────────────────────────────────────────────────

def put(agent, x, y, text):
    """text at (x,y) through CRSRSET and PRTASTR0."""
    agent.call("CRSRSET", "BB", x, y)
    agent.set_buf(text.encode() + b"\0", IN)
    agent.call("PRTASTR0")


def screen(agent, lines=LINES):
    agent.call("CLS")
    for y, text in enumerate(lines):
        put(agent, 0, y, text)


def rows(agent):
    return [row.rstrip() for row in agent.machine.lcd]


def cell(agent, x, y):
    """The 8 × 6 dots of the character cell (x,y)."""
    dots = agent.machine.display()["rows"]
    return [dots[8 * y + r][6 * x:6 * x + 6] for r in range(8)]


def cursor(agent):
    agent.call("CRSRPOS")
    return agent.ret_word >> 8, agent.ret_word & 0xFF


# ── text ───────────────────────────────────────────────────────────────

def test_prtank(agent):
    agent.call("CLS")
    agent.call("CRSRSET", "BB", 3, 1)
    agent.call("PRTANK", "B", ord("A"))
    assert agent.ret_bool is False
    assert rows(agent)[1] == "   A"
    assert cursor(agent) == (4, 1)


def test_prtank_last_column(agent):
    agent.call("CLS")
    agent.call("CRSRSET", "BB", 25, 0)
    agent.call("PRTANK", "B", ord("Z"))
    assert agent.ret_bool is True
    assert rows(agent)[0] == " " * 25 + "Z"
    assert cursor(agent) == (25, 0)


@pytest.mark.parametrize("data,end,shown", [(b"AB#CD\0", "#", "AB"), (b"HELLO\0", "\0", "HELLO")])
def test_prtastr(agent, data, end, shown):
    agent.call("CLS")
    agent.call("CRSRSET", "BB", 0, 2)
    agent.set_buf(data, IN)
    agent.call("PRTASTR", "B", ord(end))
    assert rows(agent)[2] == shown
    assert agent.ret_word == agent.buf_address + IN + len(shown)


def test_prtastr0(agent):
    agent.call("CLS")
    put(agent, 2, 3, "PRTASTR0")
    assert rows(agent)[3] == "  PRTASTR0"


@pytest.mark.parametrize("data,end,shown", [(b"AB#CD\0", "#", "AB"), (b"AB\0CD#", "#", "AB CD")])   # &00 is a space
def test_prtbstr(agent, data, end, shown):
    agent.call("CLS")
    agent.call("CRSRSET", "BB", 0, 0)
    agent.set_buf(data, IN)
    agent.call("PRTBSTR", "B", ord(end))
    assert rows(agent)[0] == shown


def test_prtbstr0(agent):
    agent.call("CLS")
    agent.call("CRSRSET", "BB", 1, 1)
    agent.set_buf(b"PRTBSTR0\0", IN)
    agent.call("PRTBSTR0")
    assert rows(agent)[1] == " PRTBSTR0"


@pytest.mark.parametrize("graphics,count,x,y,rest,row", [
    (False, 3, 2, 1, 0, "XX   XXXXXXXXXXXXXXXXXXXXX"),       # character coordinates
    (False, 10, 20, 1, 4, "X" * 20),                        # 6 fit, 4 left
    (True, 2, 6, 8, 0, "X  XXXXXXXXXXXXXXXXXXXXXXX"),       # dot coordinates
])
def test_ersstr(agent, graphics, count, x, y, rest, row):
    screen(agent, ["", "X" * 26])
    agent.call("ERSSTR", "BBhh", graphics, count, x, y)
    assert agent.ret_byte == rest
    assert rows(agent)[1] == row


def test_rvschr(agent):
    agent.call("CLS")
    agent.call("RVSCHR", "BBB", 2, 1, 3)
    assert agent.ret_bool is True
    assert all(all(row) for x in (2, 3, 4) for row in cell(agent, x, 1))
    assert not any(any(row) for x in (1, 5) for row in cell(agent, x, 1))


# [ROM] #6,83B1: X is checked against 39 in the normal matrix, whatever the line width
@pytest.mark.parametrize("x,y", [(40, 0), (0, 4)])
def test_rvschr_out_of_range(agent, x, y):
    agent.call("RVSCHR", "BBB", x, y, 1)
    assert agent.ret_bool is False


@pytest.mark.parametrize("x,y", [(0, 0), (5, 2), (25, 3)])
def test_crsrset(agent, x, y):
    agent.call("CRSRSET", "BB", x, y)
    assert agent.ret_bool is True
    assert cursor(agent) == (x, y)
    assert agent.peek(CRSRY, 2) == bytes([y, x])


@pytest.mark.parametrize("x,y", [(26, 0), (0, 4)])
def test_crsrset_out_of_range(agent, x, y):
    agent.call("CRSRSET", "BB", 5, 2)
    agent.call("CRSRSET", "BB", x, y)
    assert agent.ret_bool is False
    assert cursor(agent) == (5, 2)


@pytest.mark.parametrize("kind", [0, 1, 2, 3])
def test_crsrstat(agent, kind):
    agent.call("CRSRSTAT", "B", kind)
    assert agent.peek(CRSRT)[0] == kind


def test_setank(agent):
    agent.call("CRSRSET", "BB", 5, 2)
    agent.call("SETANK")
    assert cursor(agent) == (0, 0)


@pytest.mark.parametrize("width", [0, 1])
def test_lwidth_stays_26(agent, width):
    """[ROM] #6,8344 clears A before AND 01: always 26 characters, home."""
    agent.call("CRSRSET", "BB", 5, 2)
    agent.call("LWIDTH", "B", width)
    assert cursor(agent) == (0, 0)
    assert not agent.peek(LCDWK1)[0] & 0x02
    agent.call("CRSRSET", "BB", 26, 0)
    assert agent.ret_bool is False
    agent.call("CRSRSET", "BB", 25, 0)
    assert agent.ret_bool is True


# ── screen ─────────────────────────────────────────────────────────────

def test_cls_keeps_symbols(agent):
    screen(agent)
    agent.call("SMBLSET", "BB", 0, 0x80)
    agent.call("CLS")
    assert rows(agent) == ["", "", "", ""]
    agent.call("SMBLREAD", "B", 0)
    assert agent.ret_byte == 0x80


def dots(agent):
    return sum(map(sum, agent.machine.display()["rows"]))


def test_bspctr(agent):
    screen(agent)
    agent.call("BSPCTR", "B", 0)
    display = agent.machine.display()                                      # &3E to both controllers
    assert not display["on"]
    assert [part["on"] for part in display["parts"]] == [False, False]
    assert dots(agent) == 0
    agent.call("BSPCTR", "B", 1)
    display = agent.machine.display()
    assert display["on"]
    assert [part["on"] for part in display["parts"]] == [True, True]
    assert dots(agent) > 0


@pytest.mark.parametrize("name,arg,after", [
    ("UPSCRL", None, ["LINE1", "LINE2", "LINE3", ""]),
    ("DWNSCRL", None, ["", "LINE0", "LINE1", "LINE2"]),
    ("INS1LN", 1, ["LINE0", "", "LINE1", "LINE2"]),
    ("ERS1LN", 2, ["LINE0", "LINE1", "", "LINE3"]),
])
def test_scroll_and_lines(agent, name, arg, after):
    screen(agent)
    if arg is None:
        agent.call(name)
    else:
        agent.call(name, "B", arg)
    assert rows(agent) == after


def test_savelcd_loadlcd(agent):
    screen(agent)
    agent.set_buf(bytes(156))
    agent.call("SAVELCD", "B", 1)
    assert any(agent.buf(156))
    agent.call("LOADLCD", "B", 3)
    assert rows(agent) == ["LINE0", "LINE1", "LINE2", "LINE1"]


# ── status symbols ─────────────────────────────────────────────────────

@pytest.mark.parametrize("aset,bits", [(0, 0x80 | 0x02), (1, 0x40 | 0x04), (2, 0x80 | 0x08)])
def test_smblset_smblread(agent, aset, bits):
    agent.call("SMBLSET", "BB", aset, bits)
    agent.call("SMBLREAD", "B", aset)
    assert agent.ret_byte == bits
    assert agent.peek(SMBL_RAM[aset])[0] == bits


@pytest.mark.parametrize("line,aset,bits", [(7, 0, 0x40), (6, 1, 0x20), (4, 2, 0x02)])
def test_statsym(agent, line, aset, bits):
    agent.call("STATSYMSET", "BB", line, bits)
    agent.call("STATSYMGET", "B", line)
    assert agent.ret_byte == bits
    agent.call("SMBLREAD", "B", aset)
    assert agent.ret_byte == bits


# ── character set ──────────────────────────────────────────────────────

def test_cgmode(agent):
    agent.call("CGMODE", "B", 1)
    assert agent.peek(LCDWK1)[0] & 0x04
    agent.call("CGMODE", "B", 0)
    assert not agent.peek(LCDWK1)[0] & 0x04


GLYPH = bytes([0x7F, 0x41, 0x5D, 0x41, 0x7F, 0x00])     # GPRINT format: one byte per column


NORMAL = struct.pack("<HB", 0xAFE4, 6)                  # normal table #6,AFE4


@pytest.mark.parametrize("bank", [0, 1])
def test_cgset80_keeps_the_bank(agent, bank):
    agent.call("CGSET80", "B", bank)
    assert agent.peek(UPACGA, 3) == struct.pack("<HB", agent.buf_address, bank)


def test_cgset80_null_is_the_normal_table(agent):
    agent.call("CGSET80", "B", 1)
    agent.call("CGSET80_NULL", "B", 3)
    assert agent.peek(UPACGA, 3) == NORMAL


def test_cgset80_cgnorm80(agent):
    assert agent.peek(UPACGA, 3) == NORMAL
    agent.set_buf(GLYPH)
    agent.call("CGSET80", "B", 0)
    agent.call("CLS")
    agent.call("CRSRSET", "BB", 0, 0)
    agent.call("PRTANK", "B", 0x80)
    dots = cell(agent, 0, 0)
    assert [[dots[r][c] for r in range(8)] for c in range(6)] == \
           [[(byte >> r) & 1 for r in range(8)] for byte in GLYPH]
    agent.call("CGNORM80")
    assert agent.peek(UPACGA, 3) == NORMAL
