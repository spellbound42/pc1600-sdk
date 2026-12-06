"""util/file: sdkPathToFcb. sdkReadAvailableBytes: test_util_file_disk.py."""

import pytest

FCB_SIZE, FDVNO, FNAM, FEXT = 57, 0x01, 0x09, 0x11
PATH = 128                              # buf offset of the path


def fcb(agent, path):
    """sdkPathToFcb(path): result, device, name, extension."""
    agent.set_buf(bytes([0xEE] * FCB_SIZE))
    agent.set_buf(path + b"\0", PATH)
    agent.call("sdkPathToFcb")
    data = agent.buf(FCB_SIZE)
    return agent.ret_bool, data[FDVNO:FDVNO + 4], data[FNAM:FNAM + 8], data[FEXT:FEXT + 3], data


# ── valid paths ────────────────────────────────────────────────────────

@pytest.mark.parametrize("path,device,name,ext", [
    (b"S1:A", b"S1\0\0", b"A       ", b"   "),
    (b"S2:TEST.BAS", b"S2\0\0", b"TEST    ", b"BAS"),
    (b"COM1:X.Y", b"COM1", b"X       ", b"Y  "),
    (b"X:ABCDEFGH.IJK", b"X\0\0\0", b"ABCDEFGH", b"IJK"),
    (b"S1:A.", b"S1\0\0", b"A       ", b"   "),                       # '.' without extension
    (b"S1:0`@#$%^&.()-", b"S1\0\0", b"0`@#$%^&", b"()-"),            # characters of CHARTAB
    (b"S1:_{}'", b"S1\0\0", b"_{}'    ", b"   "),
    (b"S1:\xA6\xDF", b"S1\0\0", b"\xA6\xDF      ", b"   "),          # &A6-&DF
])
def test_valid(agent, path, device, name, ext):
    ok, dev, nam, ex, data = fcb(agent, path)
    assert ok
    assert (dev, nam, ex) == (device, name, ext)
    assert data[0] == 0 and data[5:FNAM] == bytes(4)                  # rest of the FCB cleared
    assert data[0x14:FCB_SIZE] == bytes(FCB_SIZE - 0x14)


@pytest.mark.parametrize("path,name,ext", [
    (b"S1:*", b"????????", b"???"),                                   # * without extension: ???
    (b"S1:AB*", b"AB??????", b"???"),
    (b"S1:A*Z.BAS", b"A???????", b"BAS"),                             # characters after * are lost
    (b"S1:*.B*", b"????????", b"B??"),
    (b"S1:A*.", b"A???????", b"   "),                                 # '.' alone: empty extension
    (b"S1:?B.?", b"?B      ", b"?  "),
])
def test_wildcards(agent, path, name, ext):
    ok, _, nam, ex, _ = fcb(agent, path)
    assert ok
    assert (nam, ex) == (name, ext)


# ── invalid paths ──────────────────────────────────────────────────────

@pytest.mark.parametrize("path", [
    b"",
    b"TEST.BAS",                         # no device
    b":A",                               # empty device
    b"1S:A",                             # device starts with a digit
    b"COM12:A",                          # device longer than 4
    b"s1:A",                             # lower case device
    b"S1:",                              # no name
    b"S1:.BAS",                          # empty name
    b"S1:ABCDEFGHI",                     # name longer than 8, not cut
    b"S1:A.BASX",                        # extension longer than 3, not cut
    b"S1:a",                             # lower case
    b"S1:A B",                           # space
    b"S1:A\"B",                          # quote
    b"S1:A.B.C",                         # second '.'
    b"S1:A+B",                           # not in CHARTAB
    b"S1:\xA5",                          # below &A6
    b"S1:\xE0",                          # above &DF
])
def test_invalid(agent, path):
    assert not fcb(agent, path)[0]

