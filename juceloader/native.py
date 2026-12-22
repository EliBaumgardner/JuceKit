"""The Swift helper that reads and sends MIDI and lists windows, which Python's standard library cannot do: compiled once per source version into the state folder."""

import hashlib
import subprocess
from pathlib import Path

from juceloader import history
from juceloader.errors import LoaderError

SOURCE = Path(__file__).parent / "native" / "jlhelper.swift"


def helper_path() -> Path:
    """The compiled helper for the current source, compiling it with swiftc the first time."""
    digest = hashlib.sha256(SOURCE.read_bytes()).hexdigest()[:12]
    binary = history._state_dir() / "bin" / f"jlhelper-{digest}"
    if binary.is_file():
        return binary
    binary.parent.mkdir(parents=True, exist_ok=True)
    try:
        result = subprocess.run(["swiftc", "-O", str(SOURCE), "-o", str(binary)], capture_output=True, text=True, check=False)
    except FileNotFoundError:
        raise LoaderError("swiftc not found; install the Xcode command line tools (xcode-select --install) to test in a DAW") from None
    if result.returncode != 0:
        raise LoaderError(f"could not compile the MIDI and window helper:\n{result.stderr.strip()}")
    return binary


def run_helper(arguments: list[str], timeout: float = 30.0) -> str:
    """Run the helper to completion and return what it printed; a failure stops with its message."""
    result = subprocess.run([str(helper_path()), *arguments], capture_output=True, text=True, timeout=timeout, check=False)
    if result.returncode != 0:
        raise LoaderError(result.stderr.strip() or f"helper {arguments[0]} failed")
    return result.stdout


def start_helper(arguments: list[str]) -> subprocess.Popen:
    """Start the helper in the background with its output piped, for a command that runs for a while."""
    return subprocess.Popen([str(helper_path()), *arguments], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
