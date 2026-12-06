"""Which stubs a run uses, whether they are older than their sources, and the build of the stale ones.

make -q does not answer this: the target sdk of mk/pc1600.mk is phony, so make always relinks.
"""

import re
import subprocess
from pathlib import Path

TEST = Path(__file__).resolve().parent
SDK = TEST.parent
LIB = SDK / "build" / "libpc1600.lib"
STUB = "STUB.BIN"
LOCAL_INCLUDE = re.compile(r'^\s*#include\s+"([^"]+)"', re.MULTILINE)


def common_sources():
    """Sources every stub is built from: the SDK, its build rules and the test agent."""
    files = [SDK / "crt0.s", LIB, SDK / "build" / "crt0.rel"]
    for pattern in ("include/**/*.h", "src/**/*.c", "src/**/*.s", "mk/*.mk"):
        files += SDK.glob(pattern)
    files += (TEST / "agent").glob("*")
    return files


def stub_sources(directory):
    """stub.c, its Makefile and the files stub.c includes by a relative path."""
    stub_c = directory / "stub.c"
    files = [stub_c, directory / "Makefile"]
    if stub_c.exists():
        files += [(directory / name).resolve() for name in LOCAL_INCLUDE.findall(stub_c.read_text())]
    return files


def newest(files):
    return max((path.stat().st_mtime for path in files if path.is_file()), default=0)


def stale(directories):
    """The stub directories (relative to test/) whose STUB.BIN is missing or older than a source."""
    common = newest(common_sources())
    result = []
    for directory in sorted(set(directories)):
        binary = directory / STUB
        built = binary.stat().st_mtime if binary.exists() else -1
        if built < max(common, newest(stub_sources(directory))):
            result.append(str(directory.relative_to(TEST)))
    return result


def build_stale(directories):
    """Builds the stale stubs (make also rebuilds the lib if needed).
    Returns the rebuilt ones; raises RuntimeError with the make output if a build fails or leaves one stale."""
    rebuilt = stale(directories)
    for name in rebuilt:
        result = subprocess.run(["make", "-C", str(TEST / name)], capture_output=True, text=True)
        if result.returncode:
            raise RuntimeError(f"build of {name} failed:\n{result.stdout}{result.stderr}")
    left = stale(directories)
    if left:
        raise RuntimeError(f"still stale after the build: {', '.join(left)}")
    return rebuilt
