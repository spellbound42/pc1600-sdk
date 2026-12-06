"""rom/timer: calendar clock, timers and their interrupts, mask, power-on, password, A/D.

Each test starts at the fixed instant 2000-01-01 00:00:00 (fixture agent: sync-clock), then the clock
runs in machine time across the calls of the test; a clock set by SWRT stays set.
"""

import pytest

KEY_NONE = 0x00
TIMER_IRQ_WAKEUP, TIMER_IRQ_ALARM1, TIMER_IRQ_ALARM2 = 0x80, 0x40, 0x20
SRINP_PASSWORD = 0x04
PON_HOURLY_BEEP, PON_WAKEUP_BEEP, PON_WAKEUP, PON_CI = 0x08, 0x04, 0x02, 0x01
ALARM_BEEP_1, ALARM_BEEP_2 = 0x01, 0x02
SINIT_ALL_RESET = 0x00

TIMER_REQUEST = 0xF127                  # BASIC timer requests: b7 WAKE$(0), b6 ON TIME$, b5 ALARM$
KEYWK2 = 0xF07A                         # b4 forced return of KEYGET
AT_0001 = bytes([0x01, 0x01, 0x00, 0x01, 0x00])   # 01/01 00:01, one minute after the test's start


def get(agent, name, fmt="", *args):
    agent.call(name, fmt, *args)
    return agent.ret_byte


# ── calendar clock ─────────────────────────────────────────────────────

def test_srrt_after_resume(agent):
    agent.set_buf(b"\xEE" * 5)
    agent.call("SRRT")
    assert agent.buf(5) == bytes([0x01, 0x01, 0x00, 0x00, 0x00])


def test_swrt_srrt(agent):
    data = bytes([0x0B, 0x22, 0x13, 0x45, 0x50])
    agent.set_buf(data)
    agent.call("SWRT_SRRT")
    assert agent.buf(5, 8) == data


def test_swrt_keeps_fields_of_ff(agent):
    """A field of &FF keeps its value (TR: a nibble of &F). The emulator keeps a field with any F."""
    agent.set_buf(bytes([0x05, 0xFF, 0x13, 0xFF, 0xFF]))
    agent.call("SWRT_SRRT")
    assert agent.buf(5, 8) == bytes([0x05, 0x01, 0x13, 0x00, 0x00])


def test_swrt_destroys_the_data(agent):
    data = bytes([0x0B, 0x22, 0x13, 0x45, 0x50])
    agent.set_buf(data)
    agent.call("SWRT_SRRT")
    assert agent.buf(5) != data


def test_clock_runs(agent):
    agent.call("SRRT_TICK", timeout=3)
    assert agent.buf(5) == bytes([0x01, 0x01, 0x00, 0x00, 0x00])
    assert agent.buf(5, 8) == bytes([0x01, 0x01, 0x00, 0x00, 0x01])


# ── timers ─────────────────────────────────────────────────────────────

@pytest.mark.parametrize("write,read", [("SWWT", "SRWT"), ("SWA1T", "SRA1T"), ("SWA2T", "SRA2T")])
def test_timer_write_read(agent, write, read):
    agent.set_buf(bytes([0x03, 0x04, 0x05, 0x06, 0x00]))
    agent.call(write)
    agent.set_buf(b"\xEE" * 5)
    agent.call(read)
    assert agent.buf(5) == bytes([0x03, 0x04, 0x05, 0x06, 0xEE])   # the fifth byte is not written


@pytest.mark.parametrize("write,irq", [
    ("SWWT", TIMER_IRQ_WAKEUP),
    ("SWA1T", TIMER_IRQ_ALARM1),
    ("SWA2T", TIMER_IRQ_ALARM2),
])
def test_timer_interrupt(agent, write, irq):
    """The timer at 00:01 with its bit in the mask: the default handler (#0,0FB7, 0FBD, 0FC3) sets
    the same bit in &F127."""
    agent.set_buf(AT_0001)
    agent.call(write)
    agent.call("SWMSK", "B", get(agent, "SRMSK") | irq)
    agent.run()
    agent.machine.send("wait 30s")
    assert agent.peek(TIMER_REQUEST)[0] & irq == 0
    agent.machine.send("wait 32s")
    agent.stop()
    assert agent.peek(TIMER_REQUEST)[0] & irq


def test_timer_interrupt_masked(agent):
    agent.set_buf(AT_0001)
    agent.call("SWA2T")
    agent.call("SWMSK", "B", get(agent, "SRMSK") & ~TIMER_IRQ_ALARM2)
    agent.idle(62)
    assert agent.peek(TIMER_REQUEST)[0] & TIMER_IRQ_ALARM2 == 0


def test_alarm2_ends_keyget(agent):
    """[ROM] #0,0FC3: the default ALARM$ handler sets b4 of &F07A, KEYGET returns KEY_NONE."""
    agent.set_buf(AT_0001)
    agent.call("SWA2T")
    agent.call("SWMSK", "B", get(agent, "SRMSK") | TIMER_IRQ_ALARM2)
    agent.start_call("KEYGET")
    agent.machine.send("wait 30s")
    calls = agent.calls
    agent.finish_call(timeout=40)
    assert agent.ret_byte == KEY_NONE
    assert agent.calls == calls + 1             # it was still waiting after 30 s
    assert agent.peek(KEYWK2)[0] & 0x10


# ── mask, power-on, alarm beep ─────────────────────────────────────────

@pytest.mark.parametrize("mask", [0x03, 0x23, 0xE3])
def test_swmsk_srmsk(agent, mask):
    agent.call("SWMSK", "B", mask)
    assert get(agent, "SRMSK") == mask


@pytest.mark.parametrize("cond", [0x00, PON_CI, PON_WAKEUP | PON_WAKEUP_BEEP, PON_HOURLY_BEEP])
def test_swpon_srpon(agent, cond):
    agent.call("SWPON", "B", cond)
    assert get(agent, "SRPON") == cond


@pytest.mark.parametrize("alarms", [0x00, ALARM_BEEP_1, ALARM_BEEP_2, ALARM_BEEP_1 | ALARM_BEEP_2])
def test_swab_srab(agent, alarms):
    agent.call("SWAB", "B", alarms)
    assert get(agent, "SRAB") == alarms


def test_sinit_all_reset(agent):
    agent.call("SWMSK", "B", 0xE3)
    agent.call("SINIT", "B", SINIT_ALL_RESET)
    assert get(agent, "SRMSK") == 0x02          # [ROM] default after ALL RESET


# ── password ───────────────────────────────────────────────────────────

def test_password(agent):
    assert get(agent, "SRINP") & SRINP_PASSWORD == 0
    agent.set_buf(b"SECRET12")
    agent.call("SWPASS")
    assert get(agent, "SRINP") & SRINP_PASSWORD
    agent.set_buf(b"SECRET13")
    agent.call("SPASSCHK")
    assert agent.ret_bool is False
    assert get(agent, "SRINP") & SRINP_PASSWORD
    agent.set_buf(b"SECRET12")
    agent.call("SPASSCHK")
    assert agent.ret_bool is True
    assert get(agent, "SRINP") & SRINP_PASSWORD == 0    # cleared


# ── reads ──────────────────────────────────────────────────────────────

def start_cause(raw):
    """[ROM] #0,034B: the reset turns the sub-CPU's cause into the start cause of &FA1B."""
    c = 0
    for _ in range(3):
        raw = ((raw << 1) | (raw >> 7)) & 0xFF
        c = (c >> 1) | ((raw & 1) << 7)
    raw = ((raw << 1) | (raw >> 7)) & 0xFF
    for _ in range(4):
        raw = ((raw << 1) | (raw >> 7)) & 0xFF
        c = (c >> 1) | ((raw & 1) << 7)
    return 0x01 if c & 0x08 else (c or 0x10)


def test_srrst(agent):
    """A new machine starts with ALL RESET."""
    assert start_cause(get(agent, "SRRST")) == 0x01


def test_voltages(agent):
    """The emulator gives &C0, clear of the low battery levels &AF (SRA0) and &A8 (SRA2)."""
    assert get(agent, "SRA0") > 0xBE
    assert get(agent, "SRA2") >= 0xA8


def test_sra1_and_swa1a(agent):
    agent.call("SWA1A", "BB", 0xC0, 0x40)
    assert get(agent, "SRA1") == 0x00           # nothing drives the analog input in the emulator


def test_sbeep(agent):
    agent.call("SBEEP")
