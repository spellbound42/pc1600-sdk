"""Remote calls into a stub of the SDK test suite, see README.md and agent/agent.h."""

import re
import struct
from pathlib import Path

CPU = "SC7852"
START = 0xD000

# CALLBLOCK of agent.h
CMD, COUNT, FN, ARGS, RET, BUF = 0, 1, 2, 4, 20, 24
ARGS_SIZE, BUF_SIZE = 16, 256
AGENT_CALL, AGENT_EXIT = 0x01, 0xFF


class AgentError(Exception):
    pass


def read_map(path: Path) -> dict[str, int]:
    """Global symbols of a linker map: name -> address."""
    symbols = {}
    for line in path.read_text().splitlines():
        m = re.match(r"\s+([0-9A-F]{8})\s+(\S+)", line)
        if m:
            symbols[m.group(2)] = int(m.group(1), 16)
    return symbols


class Agent:
    def __init__(self, machine, stub_dir: Path):
        self.machine = machine
        self.bin = stub_dir / "STUB.BIN"
        if not self.bin.exists():
            raise AgentError(f"{self.bin} missing, build the stubs: make -C sdk/test")
        self.symbols = read_map(stub_dir / "build" / "STUB.map")
        self.ready = self.symbols["_agentReady"]
        self.cb = self.symbols["_cb"]
        code_end = self.symbols["s__GSFINAL"] + self.symbols["l__GSFINAL"]
        if code_end > self.symbols["s__DATA"]:
            raise AgentError(f"stub code ends at {code_end:#x}, above DATA_LOC {self.symbols['s__DATA']:#x}")

    @classmethod
    def start(cls, machine, stub_dir: Path, program: bool = False) -> "Agent":
        """Loads the stub and runs it to agentReady. program: from line 10 of a BASIC program."""
        agent = cls(machine, stub_dir)
        machine.key("mode").type("NEW0").key("mode").wait(1)
        machine.load(agent.bin)
        if program:
            machine.key("mode").type(f"10 CALL &{START:X}").key("mode").wait(1)   # lines in PRO mode
            machine.command("type RUN")              # no settle wait: the agent never settles
        else:
            machine.command(f"type CALL &{START:X}")
        machine.run_to(CPU, agent.ready, 5)
        return agent

    # ── memory ─────────────────────────────────────────────────────────

    def peek(self, address: int, count: int = 1) -> bytes:
        return self.machine.peek(CPU, "memory", address, count)

    def poke(self, address: int, data: bytes) -> None:
        if data:
            self.machine.poke(CPU, "memory", address, data)

    def address(self, name: str) -> int:
        """Address of a global C symbol of the stub, e.g. address("fcb")."""
        symbol = self.symbols.get(f"_{name}")
        if symbol is None:
            raise AgentError(f"no symbol {name} in the stub")
        return symbol

    @property
    def buf_address(self) -> int:
        return self.cb + BUF

    def buf(self, count: int = BUF_SIZE, offset: int = 0) -> bytes:
        return self.peek(self.buf_address + offset, count)

    def cstr(self, offset: int = 0) -> str:
        """The &00 terminated string in buf at offset."""
        return self.buf(BUF_SIZE - offset, offset).split(b"\0")[0].decode("latin-1")

    def set_buf(self, data: bytes, offset: int = 0) -> None:
        if offset + len(data) > BUF_SIZE:
            raise AgentError("data does not fit into buf")
        self.poke(self.buf_address + offset, data)

    # ── calls ──────────────────────────────────────────────────────────

    def call(self, name: str, fmt: str = "", *args, timeout: float = 5) -> "Agent":
        """Calls the thunk call_<name> with args packed by struct format fmt (little endian)."""
        self._post(name, fmt, *args)
        return self.finish_call(timeout)       # run_to runs the paused machine on past agentReady

    def start_call(self, name: str, fmt: str = "", *args) -> "Agent":
        """Starts a call and lets the machine run; for a function that waits, e.g. for a key.
        The machine runs while the test presses keys or waits, finish_call() takes the result."""
        self._post(name, fmt, *args)
        self._leave_ready()
        return self

    def _post(self, name: str, fmt: str = "", *args) -> None:
        """Writes a call of the thunk call_<name> into the mailbox."""
        thunk = self.symbols.get(f"_call_{name}")
        if thunk is None:
            raise AgentError(f"no thunk call_{name} in the stub")
        data = struct.pack("<" + fmt, *args)
        if len(data) > ARGS_SIZE:
            raise AgentError(f"arguments of {name} take {len(data)} bytes, at most {ARGS_SIZE}")
        self._name, self._before = name, self.peek(self.cb + COUNT)[0]
        self.poke(self.cb + FN, struct.pack("<H", thunk) + data)
        self.poke(self.cb + CMD, bytes([AGENT_CALL]))

    def finish_call(self, timeout: float = 5) -> "Agent":
        self.seconds = self.machine.run_to(CPU, self.ready, timeout)   # machine time of the call
        cmd, count = self.peek(self.cb + CMD, 2)
        if cmd != 0 or count != (self._before + 1) & 0xFF:
            raise AgentError(f"call of {self._name} did not complete "
                             f"(cmd {cmd:#x}, count {self._before} -> {count})")
        return self

    @property
    def calls(self) -> int:
        """Calls completed since the snapshot (count, 8 bit)."""
        return self.peek(self.cb + COUNT)[0]

    def idle(self, seconds: float) -> "Agent":
        """Lets the idle agent run for seconds of machine time, e.g. while a key is held, then
        stops at agentReady again."""
        self.run()
        self.machine.send(f"wait {seconds}s")
        return self.stop()

    def run(self) -> "Agent":
        """Lets the idle agent run until stop(); the test may wait and peek in between."""
        self._leave_ready()
        return self

    def stop(self) -> "Agent":
        self.machine.run_to(CPU, self.ready, 1)
        return self

    def exit(self) -> None:
        """Lets the stub return to BASIC."""
        self.poke(self.cb + CMD, bytes([AGENT_EXIT]))
        self._leave_ready()

    def _leave_ready(self) -> None:
        # Paused at agentReady, for a test that waits itself before run_to. The machine runs only
        # within a wait, and a breakpoint set after resume on the PC stops it at once: step off first.
        self.machine.step()
        self.machine.resume()

    # ── results ────────────────────────────────────────────────────────

    def _ret(self) -> bytes:
        return self.peek(self.cb + RET, 4)

    @property
    def ret_byte(self) -> int:
        return self._ret()[0]

    @property
    def ret_bool(self) -> bool:
        value = self.ret_byte
        if value not in (0, 1):
            raise AgentError(f"BOOL result {value:#x} is neither TRUE nor FALSE")
        return value == 1

    @property
    def ret_word(self) -> int:
        return struct.unpack("<H", self._ret()[:2])[0]

    @property
    def ret_ulong(self) -> int:
        return struct.unpack("<I", self._ret())[0]
