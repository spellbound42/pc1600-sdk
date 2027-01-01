"""Input ports the emulator does not have, such as those of a gamepad."""

from sdkcall import CPU

IN_A, LD_A = 0xDB, 0x3E                       # IN A,(n) and LD A,n: two bytes each, no flags


class SimulatedPorts:
    """Replaces every IN A,(port) in the given functions of the stub by LD A,value. The code is
    patched, so restore_state brings the original back."""

    def __init__(self, agent, *functions):
        self.agent = agent
        self.places = []                      # (port, address of the operand) in the order of the code
        starts = sorted(set(agent.symbols.values()))
        for name in functions:
            start = agent.address(name)
            end = next(address for address in starts if address > start)
            code = agent.peek(start, end - start)
            self.places += [(code[i + 1], start + i) for i in range(len(code) - 1)
                            if code[i] == IN_A and 0x90 <= code[i + 1] <= 0x9F]

    def set(self, port, *values):
        """One value for all reads of the port, or one for each read in the order of the code."""
        places = [address for p, address in self.places if p == port]
        assert places, f"port {port:#x} is not read"
        values = values * len(places) if len(values) == 1 else values
        assert len(values) == len(places)
        for address, value in zip(places, values):
            self.agent.machine.poke(CPU, "memory", address, bytes([LD_A, value]))
