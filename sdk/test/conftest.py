"""SDK test suite. Build the stubs: make -C sdk/test
Run: python3 -m pytest sdk/test -n auto

One machine per test file: it boots the stub of the file's directory once and saves the state at
agentReady. Every test starts from that state.

A test file can set MACHINE (options of the machine, e.g. {"slot_2": "CE-1600M"}) and define
prepare(machine), which runs in BASIC before the stub is loaded, e.g. to format a RAM disk.
PROGRAM = True starts the stub from line 10 of a BASIC program instead of a direct CALL.
"""

import pytest

import stubs
from sdkcall import Agent

pytest_plugins = ["calcu_testkit"]

STUBS = pytest.StashKey[str]()


def stub_directories(config):
    """The stub directories under the paths of the command line (without ::test ids)."""
    found = []
    for arg in config.args:
        path = (config.invocation_params.dir / arg.split("::")[0]).resolve()
        start = path.parent if path.is_file() else path
        found += [stub_c.parent for stub_c in start.rglob("stub.c")]
        if path.is_file() and (start / "stub.c").exists():
            found.append(start)
    return found


def pytest_configure(config):
    if not hasattr(config, "workerinput"):
        directories = set(stub_directories(config))
        try:
            rebuilt = stubs.build_stale(directories)    # on the controller, before xdist starts the workers
        except RuntimeError as error:
            pytest.exit(str(error), returncode=pytest.ExitCode.USAGE_ERROR)
        state = f"{len(rebuilt)} rebuilt ({', '.join(rebuilt)})" if rebuilt else "up to date"
        config.stash[STUBS] = f"{len(directories)}, {state}"


def pytest_calcu_report_facts(config):
    """The lib and the stubs of the run in the header of the driver's report."""
    from calcu_testkit.report import sha256   # the driver's report

    return {"libpc1600.lib": f"{stubs.LIB} {sha256(stubs.LIB)}", "Stubs": config.stash.get(STUBS, "?")}


@pytest.fixture(scope="module")
def _ready(request, tmp_path_factory):
    from calcu_testkit import path_names    # late: the plugin must be registered first
    from calcu_testkit.pc1600 import Machine

    work = tmp_path_factory.mktemp(request.path.parent.name)
    options = getattr(request.module, "MACHINE", {})      # e.g. MACHINE = {"slot_2": "CE-1600M"}
    machine = Machine(work / "machine", project=request.config.rootpath, paths=path_names(request.config),
                      **options)
    prepare = getattr(request.module, "prepare", None)
    if prepare:
        prepare(machine)
    agent = Agent.start(machine, request.path.parent, getattr(request.module, "PROGRAM", False))
    state = work / "ready.state"
    machine.save_state(state)
    yield agent, state
    machine.close()


@pytest.fixture
def agent(_ready):
    agent, state = _ready
    agent.machine.restore_state(state)
    agent.machine.command("sync-clock")     # each test starts at the fixed instant 2000-01-01 00:00:00
    return agent
