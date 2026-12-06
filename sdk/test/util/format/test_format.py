"""util/format: sdkFcbNameTo83, sdkFcbNameToFilename, sdkUshortToDec, sdkUlongToDec, sdkUshortToDecGrouped,
sdkUlongToDecGrouped, sdkByteToHex, sdkWordToHex."""

import pytest

FILL = 0xEE     # buf is filled with this before a call, to see how far a function writes
IN = 128        # input offset in buf, see stub.c


def written(agent, count):
    """The first count bytes of buf after a call on a filled buf."""
    return agent.buf(count)


def prefill(agent):
    agent.set_buf(bytes([FILL]) * 32)


@pytest.mark.parametrize("name,text", [
    (b"README  TXT", "README  .TXT"),
    (b"A       B  ", "A       .B  "),
    (b"           ", "        .   "),
])
def test_format83(agent, name, text):
    prefill(agent)
    agent.set_buf(name, IN)
    agent.call("sdkFcbNameTo83")
    assert written(agent, 14) == text.encode() + bytes([0, FILL])
    assert agent.ret_word == agent.buf_address


@pytest.mark.parametrize("name,text", [
    (b"README  TXT", "README.TXT"),
    (b"A       B  ", "A.B"),
    (b"FILENAMEEXT", "FILENAME.EXT"),   # full length
    (b"README     ", "README"),         # no extension, no '.'
    (b"           ", ""),
    (b"A???????B  ", "A???????.B"),     # wildcards are copied
])
def test_fcb_name_to_filename(agent, name, text):
    prefill(agent)
    agent.set_buf(name, IN)
    agent.call("sdkFcbNameToFilename")
    assert written(agent, len(text) + 2) == text.encode() + bytes([0, FILL])
    assert agent.ret_word == agent.buf_address


@pytest.mark.parametrize("value,width,text", [
    (0, 1, "0"),
    (7, 3, "  7"),
    (1234567, 8, " 1234567"),
    (100, 3, "100"),                    # exact fit
    (4294967295, 10, "4294967295"),     # largest ULONG32
    (1000, 3, "***"),                   # does not fit
    (5, 0, ""),                         # width 0
])
def test_ulong_to_dec(agent, value, width, text):
    prefill(agent)
    agent.call("sdkUlongToDec", "IB", value, width)
    assert written(agent, width + 2) == text.encode() + bytes([0, FILL])
    assert agent.ret_word == agent.buf_address


@pytest.mark.parametrize("value,width,text", [
    (0, 1, "0"),
    (7, 3, "  7"),
    (100, 3, "100"),                    # exact fit
    (65535, 5, "65535"),                # largest USHORT16
    (65535, 7, "  65535"),
    (1000, 3, "***"),                   # does not fit
    (5, 0, ""),                         # width 0
])
def test_ushort_to_dec(agent, value, width, text):
    prefill(agent)
    agent.call("sdkUshortToDec", "HB", value, width)
    assert written(agent, width + 2) == text.encode() + bytes([0, FILL])
    assert agent.ret_word == agent.buf_address


@pytest.mark.parametrize("value,width,separator,text", [
    (0, 1, ",", "0"),
    (999, 3, ",", "999"),
    (1000, 5, ",", "1,000"),            # exact fit
    (123456, 7, ",", "123,456"),        # no separator in front
    (123456, 9, ",", "  123,456"),
    (4294967295, 13, ",", "4,294,967,295"),     # largest ULONG32
    (1048576, 11, ".", "  1.048.576"),
    (1048576, 9, " ", "1 048 576"),
    (1000, 4, ".", "****"),             # the separator does not fit
    (1000, 3, ",", "***"),              # the digits do not fit
    (5, 0, ",", ""),                    # width 0
])
def test_ulong_to_dec_grouped(agent, value, width, separator, text):
    prefill(agent)
    agent.call("sdkUlongToDecGrouped", "IBB", value, width, ord(separator))
    assert written(agent, width + 2) == text.encode() + bytes([0, FILL])
    assert agent.ret_word == agent.buf_address


@pytest.mark.parametrize("value,width,separator,text", [
    (0, 1, ",", "0"),
    (999, 3, ",", "999"),
    (1000, 5, ",", "1,000"),            # exact fit
    (65535, 6, ",", "65,535"),          # largest USHORT16
    (65535, 8, ".", "  65.535"),
    (12345, 6, " ", "12 345"),
    (1000, 4, ".", "****"),             # the separator does not fit
    (5, 0, ",", ""),                    # width 0
])
def test_ushort_to_dec_grouped(agent, value, width, separator, text):
    prefill(agent)
    agent.call("sdkUshortToDecGrouped", "HBB", value, width, ord(separator))
    assert written(agent, width + 2) == text.encode() + bytes([0, FILL])
    assert agent.ret_word == agent.buf_address


@pytest.mark.parametrize("value,text", [(0x00, "00"), (0x09, "09"), (0x0A, "0A"), (0xA9, "A9"), (0xFF, "FF")])
def test_byte_to_hex(agent, value, text):
    prefill(agent)
    agent.call("sdkByteToHex", "B", value)
    assert written(agent, 4) == text.encode() + bytes([0, FILL])
    assert agent.ret_word == agent.buf_address


@pytest.mark.parametrize("value,text", [(0x0000, "0000"), (0x12AB, "12AB"), (0xFFFF, "FFFF")])
def test_word_to_hex(agent, value, text):
    prefill(agent)
    agent.call("sdkWordToHex", "H", value)
    assert written(agent, 6) == text.encode() + bytes([0, FILL])
    assert agent.ret_word == agent.buf_address
