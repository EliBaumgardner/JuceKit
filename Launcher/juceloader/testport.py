"""Client for a running plugin's JUCE InterprocessConnection test port."""

import base64
import binascii
from dataclasses import dataclass
import json
import os
import socket
import struct
import time
from pathlib import Path
from typing import Callable, Optional

from juceloader import paths
from juceloader.errors import LoaderError

MAGIC = 0xF2B49E2C


class TestPortError(LoaderError):
    """Failure communicating with or decoding from a plugin's test port."""


@dataclass(frozen=True)
class PortFile:
    """Metadata read from a running plugin's port discovery file."""

    path: Path
    plugin: str
    pid: int
    port: int


def ports_dir() -> Path:
    """Return the folder where running plugins write their test port files."""
    return paths.state_dir() / "ports"


def pid_alive(pid: int) -> bool:
    """Return whether a process with the given PID exists."""
    try:
        os.kill(pid, 0)
    except PermissionError:
        return True
    except (ProcessLookupError, OverflowError):
        return False
    return True


def find_ports(
    plugin_name: str,
    directory: Optional[Path] = None,
    alive: Callable[[int], bool] = pid_alive,
) -> list[PortFile]:
    """Return live port files for the named plugin, newest first by modification time."""
    folder = ports_dir() if directory is None else directory
    if not folder.is_dir():
        return []

    found: list[tuple[float, PortFile]] = []
    for path in folder.glob("*.json"):
        try:
            mtime = path.stat().st_mtime
            data = json.loads(path.read_text(encoding="utf-8"))
        except (OSError, UnicodeDecodeError, json.JSONDecodeError):
            continue
        if not isinstance(data, dict):
            continue
        plugin = data.get("plugin")
        pid = data.get("pid")
        port = data.get("port")
        if (
            not isinstance(plugin, str)
            or not isinstance(pid, int)
            or isinstance(pid, bool)
            or not isinstance(port, int)
            or isinstance(port, bool)
        ):
            continue
        if plugin == plugin_name and alive(pid):
            found.append((mtime, PortFile(path=path, plugin=plugin, pid=pid, port=port)))

    found.sort(key=lambda item: item[0], reverse=True)
    return [entry for _, entry in found]


def encode(payload: dict) -> bytes:
    """Encode a JSON payload with JUCE's InterprocessConnection 8-byte header."""
    body = json.dumps(payload).encode("utf-8")
    return struct.pack("<II", MAGIC, len(body)) + body


def decode(data: bytes) -> dict:
    """Decode one framed message into a JSON object or raise TestPortError."""
    if len(data) < 8:
        raise TestPortError("incomplete message header")
    magic, size = struct.unpack("<II", data[:8])
    if magic != MAGIC:
        raise TestPortError(f"unexpected magic number: {magic:#x}")
    body = data[8:]
    if size != len(body):
        raise TestPortError(f"expected {size} body bytes, got {len(body)}")
    try:
        value = json.loads(body.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise TestPortError(f"invalid JSON payload: {error}") from None
    if not isinstance(value, dict):
        raise TestPortError("message payload must be a JSON object")
    return value


def request(port: int, payload: dict, timeout: float = 5.0) -> dict:
    """Send one JSON request to a plugin's test port and return its reply."""
    def recv_exact(sock: socket.socket, count: int) -> bytes:
        chunks: list[bytes] = []
        remaining = count
        while remaining > 0:
            chunk = sock.recv(remaining)
            if not chunk:
                raise TestPortError("plugin closed the test port connection")
            chunks.append(chunk)
            remaining -= len(chunk)
        return b"".join(chunks)

    try:
        with socket.create_connection(("127.0.0.1", port), timeout=timeout) as sock:
            sock.sendall(encode(payload))
            header = recv_exact(sock, 8)
            magic, size = struct.unpack("<II", header)
            if magic != MAGIC:
                raise TestPortError(f"unexpected magic number: {magic:#x}")
            body = recv_exact(sock, size)
    except OSError as error:
        raise TestPortError(f"could not reach the plugin's test port {port}: {error}") from None

    reply = decode(header + body)
    if reply.get("ok") is not True:
        error = reply.get("error")
        raise TestPortError(str(error) if error else "the plugin refused the request")
    return reply


def status(port: int) -> dict:
    """The plugin's playback status: its host, sample rate, block size, blocks processed, and whether the host is playing."""
    return request(port, {"command": "status"})


def get_state(port: int) -> bytes:
    """The plugin's state, as the bytes a host saves with a session."""
    encoded = request(port, {"command": "getState"}).get("state")
    if not isinstance(encoded, str):
        raise TestPortError("the plugin's reply to getState holds no state")
    try:
        return base64.b64decode(encoded, validate=True)
    except (binascii.Error, ValueError):
        raise TestPortError("the plugin's state is not base64 text") from None


def set_state(port: int, state: bytes) -> dict:
    """Replace the plugin's state with the given bytes and return its status afterwards."""
    return request(port, {"command": "setState", "state": base64.b64encode(state).decode("ascii")})


def wait_for_port(
    plugin_name: str,
    timeout: float,
    poll: float = 0.5,
    directory: Optional[Path] = None,
    alive: Callable[[int], bool] = pid_alive,
) -> Optional[PortFile]:
    """Wait until a live port file appears for the named plugin, or return None on timeout."""
    deadline = time.monotonic() + timeout
    while True:
        ports = find_ports(plugin_name, directory=directory, alive=alive)
        if ports:
            return ports[0]
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            return None
        time.sleep(max(0.0, min(poll, remaining)))
