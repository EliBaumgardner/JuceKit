"""Recording and sending MIDI through the native helper."""

import json
import subprocess
from collections.abc import Iterable
from dataclasses import dataclass
from typing import Optional

from juceloader import native
from juceloader.errors import LoaderError


@dataclass(frozen=True)
class MidiEvent:
    """A single MIDI message captured from a source at a timestamp."""

    source: str
    time: float
    data: tuple[int, ...]


def parse_events(text: str) -> list[MidiEvent]:
    """Parse newline-delimited JSON output from the helper into MIDI events."""
    events: list[MidiEvent] = []
    for raw_line in text.splitlines():
        line = raw_line.strip()
        if not line:
            continue
        try:
            payload = json.loads(line)
        except json.JSONDecodeError:
            raise LoaderError(f"unreadable MIDI recording line: {line}") from None
        if not isinstance(payload, dict):
            raise LoaderError(f"unreadable MIDI recording line: {line}")
        if "ready" in payload:
            continue
        if "source" not in payload or "t" not in payload or "bytes" not in payload:
            raise LoaderError(f"unreadable MIDI recording line: {line}")
        source = payload["source"]
        t = payload["t"]
        raw_bytes = payload["bytes"]
        if (
            not isinstance(source, str)
            or not isinstance(t, (int, float))
            or isinstance(t, bool)
            or not isinstance(raw_bytes, list)
            or not all(isinstance(b, int) and not isinstance(b, bool) for b in raw_bytes)
        ):
            raise LoaderError(f"unreadable MIDI recording line: {line}")
        events.append(MidiEvent(source, float(t), tuple(raw_bytes)))
    return events


def notes(events: list[MidiEvent], source: str, ignore: Iterable[int] = ()) -> list[int]:
    """Return note-on pitches with velocity above zero from one source, excluding ignored pitches."""
    ignored = set(ignore)
    return [
        event.data[1]
        for event in events
        if event.source == source
        and len(event.data) >= 3
        and (event.data[0] & 0xF0) == 0x90
        and event.data[2] > 0
        and event.data[1] not in ignored
    ]


def _note_message(status_high: int, note: int, velocity: int, channel: int) -> bytes:
    """Validate MIDI note arguments and encode a three-byte channel voice message."""
    if not 0 <= note <= 127:
        raise ValueError(f"MIDI note {note} out of range 0..127")
    if not 0 <= velocity <= 127:
        raise ValueError(f"MIDI velocity {velocity} out of range 0..127")
    if not 1 <= channel <= 16:
        raise ValueError(f"MIDI channel {channel} out of range 1..16")
    return bytes([status_high | (channel - 1), note, velocity])


def note_on(note: int, velocity: int = 127, channel: int = 1) -> bytes:
    """Encode a MIDI note-on message."""
    return _note_message(0x90, note, velocity, channel)


def note_off(note: int, channel: int = 1) -> bytes:
    """Encode a MIDI note-off message."""
    return _note_message(0x80, note, 0, channel)


def sources() -> list[str]:
    """Return the available MIDI source names reported by the helper."""
    return json.loads(native.run_helper(["sources"]))


def send(destination: str, data: bytes) -> None:
    """Send raw MIDI bytes to a named destination through the helper."""
    native.run_helper(["send", destination, data.hex()])


class Recorder:
    """Records MIDI events from one or more sources over a fixed duration."""

    def __init__(self, sources: list[str], seconds: float) -> None:
        """Configure a MIDI recorder for the given source names and duration."""
        self._sources = list(sources)
        self._seconds = seconds
        self._process: Optional[subprocess.Popen[str]] = None

    def start(self) -> None:
        """Start the helper listener and wait until it signals readiness."""
        process = native.start_helper(["listen", "--seconds", str(self._seconds), *self._sources])
        ready_line = process.stdout.readline() if process.stdout is not None else ""
        if not ready_line:
            _, stderr = process.communicate()
            raise LoaderError(stderr.strip() or "the MIDI recorder did not start")
        self._process = process

    def finish(self) -> list[MidiEvent]:
        """Wait for the helper listener to finish and return the recorded MIDI events."""
        if self._process is None:
            raise LoaderError("the MIDI recorder was not started")
        process = self._process
        self._process = None
        stdout, stderr = process.communicate(timeout=self._seconds + 10)
        if process.returncode != 0:
            raise LoaderError(stderr.strip() or "the MIDI recorder failed")
        return parse_events(stdout)
