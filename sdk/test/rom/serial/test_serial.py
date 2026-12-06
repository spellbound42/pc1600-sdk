"""rom/serial: COM1 (RS-232C) on the emulator's port, fed and captured by the harness.

The port's queues and its record of sent bytes are not in the machine state: a test reads what was
sent through a capture file of its own, and feeds only what it reads itself.
"""

import struct

import pytest

COM_SELECTED, COM_1, COM_2 = 0x00, 0x01, 0x02
CRCV_OK, CRCV_NODATA, CRCV_ERROR = 0x00, 0x01, 0x02
COMERR_OVERFLOW, COMERR_TIMEOUT = 0x04, 0x02
COMEOL_CR, COMEOL_LF, COMEOL_CRLF = 0x00, 0x01, 0x02
COMDEV_COM2 = 0x40
COMOUT_MANUAL, COMOUT_RS_LOW, COMOUT_ER_LOW = 0x80, 0x02, 0x01
COMSIG_DSR, COMSIG_CD, COMSIG_CTS, COMSIG_RTS, COMSIG_DTR = 0x10, 0x08, 0x04, 0x02, 0x01
NO_SIGNALS = COMSIG_DSR | COMSIG_CD | COMSIG_CTS     # CESND, CERCV: a set bit = signal not used
STANDARD_BUFFER = 40
DIV_9600, FMT_8N1 = 8, 0x0C                           # 76800 / 9600, 8 bits, no parity, 1 stop


class Port:
    """The RS-232C port of the machine: capture of what is sent, feed of what is received."""

    def __init__(self, agent, tmp_path):
        self.agent, self.tmp, self.n = agent, tmp_path, 0
        self._capture()

    def _capture(self):
        self.n += 1
        self.file = self.tmp / f"sent{self.n}.bin"
        self.agent.machine.send(f"c1600 serial rs232c capture {self.file}")

    def sent(self) -> bytes:
        """Bytes sent since the last call; the last byte needs its character time first."""
        self.agent.idle(0.05)
        done = self.file
        self._capture()                          # another capture completes the file
        return done.read_bytes()

    def feed(self, data: bytes, settle: float = 0.2):
        self.n += 1
        f = self.tmp / f"feed{self.n}.bin"
        f.write_bytes(data)
        self.agent.machine.send(f"c1600 serial rs232c feed {f}")
        if settle:
            self.agent.idle(settle)

    def report(self):
        return self.agent.machine.send("c1600 serial rs232c report")


@pytest.fixture
def com1(agent, tmp_path):
    """COM1 selected, 9600 baud 8N1."""
    agent.call("CWDEV", "B", 0x00)
    params(agent, COM_1, DIV_9600, FMT_8N1)
    return Port(agent, tmp_path)


def params(agent, channel, div, fmt):
    agent.set_buf(struct.pack("<HB", div, fmt))
    agent.call("CWCOM", "B", channel)


def get(agent, name, fmt="", *args):
    agent.call(name, fmt, *args)
    return agent.ret_byte


def rcv(agent, name="CRCV1"):
    agent.call(name)
    return tuple(agent.peek(agent.cb + 20, 2))  # result, byte


def word(agent, name):
    agent.call(name)
    return agent.ret_word


# ── channel and parameters ─────────────────────────────────────────────

def test_default_channel_is_com2(agent):
    assert get(agent, "CRDEV") & COMDEV_COM2


@pytest.mark.parametrize("device", [0x00, COMDEV_COM2])
def test_cwdev_crdev(agent, device):
    agent.call("CWDEV", "B", device)
    assert get(agent, "CRDEV") & COMDEV_COM2 == device


@pytest.mark.parametrize("channel", [COM_1, COM_2])
def test_cwcom_crcom(agent, channel):
    params(agent, channel, 0x0010, 0x2D)
    agent.call("CRCOM", "B", channel)
    assert agent.peek(agent.ret_word, 3) == bytes([0x10, 0x00, 0x2D])


def test_cwcom_sets_the_port(com1):
    assert com1.report()["baud"] == 9600


@pytest.mark.parametrize("state,com2,kept", [(0x00, True, False), (0x01, True, True), (0x02, False, True)])
def test_creset(agent, state, com2, kept):
    """[ROM] #6,9F13: 0 sets the defaults, 1 keeps the COM1 parameters, 2 keeps everything."""
    agent.call("CRCOM", "B", COM_1)
    p = agent.ret_word
    default = agent.peek(p, 3)
    agent.call("CWDEV", "B", 0x00)
    params(agent, COM_1, DIV_9600, FMT_8N1)
    agent.call("CRESET", "B", state)
    assert bool(get(agent, "CRDEV") & COMDEV_COM2) is com2
    assert agent.peek(p, 3) == (bytes([DIV_9600, 0, FMT_8N1]) if kept else default)


def test_setters_take_the_channel(agent):
    """[ROM] #6,A338: CWIDTH, CSETEOL, CZONE set the channel in D, the readers read the selected one."""
    for ch, width, eol, zone in ((COM_1, 40, COMEOL_LF, 16), (COM_2, 60, COMEOL_CRLF, 24)):
        agent.call("CWIDTH", "BB", ch, width)
        agent.call("CSETEOL", "BB", ch, eol)
        agent.call("CZONE", "BB", ch, zone)
    agent.call("CWDEV", "B", 0x00)
    assert [get(agent, n) for n in ("CRWIDTH", "CREOL", "CRZONE")] == [40, COMEOL_LF, 16]
    agent.call("CWDEV", "B", COMDEV_COM2)
    assert [get(agent, n) for n in ("CRWIDTH", "CREOL", "CRZONE")] == [60, COMEOL_CRLF, 24]


def test_setters_on_the_selected_channel(agent):
    agent.call("CWDEV", "B", 0x00)
    agent.call("CWIDTH", "BB", COM_SELECTED, 33)
    assert get(agent, "CRWIDTH") == 33
    agent.call("CWDEV", "B", COMDEV_COM2)
    assert get(agent, "CRWIDTH") != 33


# ── send ───────────────────────────────────────────────────────────────

def test_csnda(com1):
    a = com1.agent
    assert [get(a, "CSNDA", "B", b) for b in b"HI\x00\xFF"] == [0, 0, 0, 0]
    assert com1.sent() == b"HI\x00\xFF"


@pytest.mark.parametrize("eol,sent", [(COMEOL_CR, b"\r"), (COMEOL_LF, b"\n"), (COMEOL_CRLF, b"\r\n")])
def test_csndeol(com1, eol, sent):
    a = com1.agent
    a.call("CSETEOL", "BB", COM_1, eol)
    assert get(a, "CSNDEOL") == 0
    assert com1.sent() == sent


def test_csbrk(com1):
    a = com1.agent
    a.call("CSBRK", "B", 3)
    assert a.ret_bool is False
    assert com1.sent() == b"\x00" * 3          # the emulator shows a break character as &00


def test_cesnd_no_signals_used(com1):
    a = com1.agent
    a.call("CESND", "BBB", COM_1, NO_SIGNALS, 0)
    assert get(a, "CSNDA", "B", 0x41) == 0
    assert com1.sent() == b"A"


def test_cesnd_timeout(com1):
    """All three signals used, CD is low in the emulator: CSNDA waits 1 s, then COMERR_TIMEOUT."""
    a = com1.agent
    a.call("CESND", "BBB", COM_1, 0x00, 2)
    assert get(a, "CSNDA", "B", 0x42) & COMERR_TIMEOUT
    assert com1.sent() == b""


# ── receive ────────────────────────────────────────────────────────────

def test_crcv1(com1):
    a = com1.agent
    assert rcv(a)[0] == CRCV_NODATA
    com1.feed(b"xyz")
    assert word(a, "CNUMRCV") == 3
    assert word(a, "CNUMFRE") == STANDARD_BUFFER - 3
    assert [rcv(a) for _ in range(4)] == [(0, 0x78), (0, 0x79), (0, 0x7A), (CRCV_NODATA, 0)]


def test_crcva_waits(com1):
    a = com1.agent
    a.start_call("CRCVA")
    a.machine.send("wait 0.3s")
    calls = a.calls
    com1.feed(b"Q", settle=0)
    a.finish_call()
    assert tuple(a.peek(a.cb + 20, 2)) == (CRCV_OK, 0x51)
    assert a.calls == calls + 1                 # it was still waiting before the byte


def test_crcva_eof_code(com1):
    """[ROM] #6,9FFA: &1A comes with ZF = 1, the wrapper returns it as an ordinary byte."""
    com1.feed(b"\x1aQ")
    assert rcv(com1.agent, "CRCVA") == (CRCV_OK, 0x1A)
    assert rcv(com1.agent, "CRCVA") == (CRCV_OK, 0x51)


def test_crcva_timeout(com1):
    a = com1.agent
    a.call("CERCV", "BBB", COM_1, NO_SIGNALS, 2)
    a.call("CRCVA", timeout=3)
    assert a.ret_byte == CRCV_ERROR
    assert get(a, "CRCVERR") & COMERR_TIMEOUT


def test_overflow(com1):
    a = com1.agent
    com1.feed(bytes(range(0x30, 0x30 + 60)))
    assert word(a, "CNUMRCV") == STANDARD_BUFFER - 1
    assert word(a, "CNUMFRE") == 1
    assert rcv(a)[0] == CRCV_ERROR
    assert get(a, "CRCVERR") == COMERR_OVERFLOW
    assert get(a, "CRCVERR") == 0               # read and cleared


def test_cclrrb(com1):
    a = com1.agent
    com1.feed(b"abc")
    a.call("CCLRRB")
    assert word(a, "CNUMRCV") == 0
    assert rcv(a)[0] == CRCV_NODATA


SEND_FLAGS = 0xF151


def test_cclrsb(com1):
    """[ROM] #6,A495: clears the send flags &F151 but b3, b0 = 1 only for SIN/SOUT control with 7 bits
    (format AND &8C = &88). The receive buffer stays."""
    a = com1.agent
    com1.feed(b"abc")
    a.poke(SEND_FLAGS, b"\xFF")
    a.call("CCLRSB")
    assert a.peek(SEND_FLAGS)[0] == 0x08
    assert word(a, "CNUMRCV") == 3


@pytest.mark.parametrize("size,ok,free", [
    (0x0000, True, STANDARD_BUFFER),
    (0x0050, True, 0x50),
    (0x0100, True, 0x100),
    (0x004F, False, STANDARD_BUFFER),
    (0x4000, False, STANDARD_BUFFER),
])
def test_csrcvb(com1, size, ok, free):
    a = com1.agent
    assert (get(a, "CSRCVB", "H", size) == 0) is ok
    assert word(a, "CNUMFRE") == free


def test_csrcvb_larger_buffer_takes_more(com1):
    a = com1.agent
    a.call("CSRCVB", "H", 0x0100)
    com1.feed(bytes(range(0x30, 0x30 + 60)))
    assert word(a, "CNUMRCV") == 60
    assert get(a, "CRCVERR") == 0


# ── control signals ────────────────────────────────────────────────────

@pytest.mark.parametrize("out,low", [
    (COMOUT_MANUAL, 0),
    (COMOUT_MANUAL | COMOUT_ER_LOW, COMSIG_DTR),
    (COMOUT_MANUAL | COMOUT_RS_LOW, COMSIG_RTS),
    (COMOUT_MANUAL | COMOUT_RS_LOW | COMOUT_ER_LOW, COMSIG_RTS | COMSIG_DTR),
])
def test_cwouts_crctrl(com1, out, low):
    a = com1.agent
    a.call("CWOUTS", "BB", COM_1, out)
    assert get(a, "CRCTRL", "B", COM_1) & (COMSIG_RTS | COMSIG_DTR) == low


def test_cseths_creshs(com1):
    a = com1.agent
    a.call("CWOUTS", "BB", COM_1, 0x00)         # auto handshake
    a.call("CSETHS")
    assert get(a, "CRCTRL", "B", COM_1) & (COMSIG_RTS | COMSIG_DTR) == 0
    a.call("CRESHS")
    assert get(a, "CRCTRL", "B", COM_1) & (COMSIG_RTS | COMSIG_DTR) == COMSIG_RTS | COMSIG_DTR
