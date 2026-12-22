"""Scenario loading and outcome checking for plugin DAW tests."""

import json
import math
from dataclasses import dataclass, field
from pathlib import Path
from typing import Optional

from juceloader.errors import LoaderError

_TOP_KEYS = {"seconds", "state", "screenshot", "expect"}
_EXPECT_KEYS = {"notes", "routed_notes", "status"}


@dataclass
class Scenario:
    """Expected setup and assertions loaded from a scenario JSON file."""

    seconds: float = 4.0
    state: Optional[Path] = None
    notes: Optional[list[int]] = None
    routed_notes: Optional[list[int]] = None
    status: dict = field(default_factory=dict)
    screenshot: bool = True


@dataclass
class Outcome:
    """Observed results from running a plugin test scenario in a DAW."""

    notes: list[int]
    routed_notes: Optional[list[int]] = None
    status: Optional[dict] = None
    crash_reports: list[str] = field(default_factory=list)
    log_errors: list[str] = field(default_factory=list)
    daw_running: bool = True


def _check_keys(path: Path, mapping: dict, allowed: set[str], section: str) -> None:
    """Reject unexpected keys in a scenario JSON object."""
    extra = sorted(set(mapping) - allowed)
    if extra:
        raise LoaderError(f"{path}: unknown {section} key(s): {', '.join(extra)}")


def _parse_notes(path: Path, expect: dict, key: str) -> Optional[list[int]]:
    """Validate an optional list of MIDI note numbers in 0..127."""
    if key not in expect:
        return None
    raw = expect[key]
    if not isinstance(raw, list) or any(isinstance(n, bool) or not isinstance(n, int) or not 0 <= n <= 127 for n in raw):
        raise LoaderError(f"{path}: '{key}' must be a list of MIDI notes in 0..127")
    return list(raw)


def load(path: Path) -> Scenario:
    """Load and validate a scenario JSON file."""
    path = Path(path)
    try:
        raw = path.read_text(encoding="utf-8")
    except (OSError, UnicodeDecodeError) as exc:
        raise LoaderError(f"{path}: cannot read scenario file: {exc}") from exc
    try:
        data = json.loads(raw)
    except json.JSONDecodeError as exc:
        raise LoaderError(f"{path}: invalid JSON: {exc}") from exc
    if not isinstance(data, dict):
        raise LoaderError(f"{path}: scenario must be a JSON object")

    _check_keys(path, data, _TOP_KEYS, "scenario")

    seconds = 4.0
    if "seconds" in data:
        raw_seconds = data["seconds"]
        if isinstance(raw_seconds, bool) or not isinstance(raw_seconds, (int, float)) or not math.isfinite(raw_seconds) or raw_seconds <= 0:
            raise LoaderError(f"{path}: 'seconds' must be a number above 0")
        seconds = float(raw_seconds)

    state: Optional[Path] = None
    if "state" in data:
        raw_state = data["state"]
        if not isinstance(raw_state, str) or not raw_state:
            raise LoaderError(f"{path}: 'state' must be a path string")
        candidate = Path(raw_state)
        if not candidate.is_absolute():
            candidate = path.parent / candidate
        state = candidate.resolve()
        if not state.is_file():
            raise LoaderError(f"{path}: state file does not exist: {state}")

    screenshot = True
    if "screenshot" in data:
        if not isinstance(data["screenshot"], bool):
            raise LoaderError(f"{path}: 'screenshot' must be a boolean")
        screenshot = data["screenshot"]

    expect = data.get("expect", {})
    if not isinstance(expect, dict):
        raise LoaderError(f"{path}: 'expect' must be an object")
    _check_keys(path, expect, _EXPECT_KEYS, "expect")

    status: dict = {}
    if "status" in expect:
        if not isinstance(expect["status"], dict):
            raise LoaderError(f"{path}: 'status' must be an object")
        status = dict(expect["status"])

    return Scenario(
        seconds=seconds,
        state=state,
        notes=_parse_notes(path, expect, "notes"),
        routed_notes=_parse_notes(path, expect, "routed_notes"),
        status=status,
        screenshot=screenshot,
    )


def failures(scenario: Scenario, outcome: Outcome) -> list[str]:
    """Judge a test run outcome against a scenario and return failure messages."""
    found: list[str] = []
    if not outcome.daw_running:
        found.append("the DAW is no longer running")
    found.extend(f"crash report: {name}" for name in outcome.crash_reports)
    found.extend(f"DAW log: {line}" for line in outcome.log_errors)
    if scenario.notes is not None and outcome.notes[:len(scenario.notes)] != scenario.notes:
        found.append(f"expected notes {scenario.notes} at the start, played {outcome.notes}")
    if scenario.routed_notes is not None:
        if outcome.routed_notes is None:
            found.append("expected routed notes but no probe port is set")
        elif outcome.routed_notes[:len(scenario.routed_notes)] != scenario.routed_notes:
            found.append(f"expected routed notes {scenario.routed_notes} at the start, the probe received {outcome.routed_notes}")
    if scenario.status:
        if outcome.status is None:
            found.append("expected plugin status but the plugin has no test port")
        else:
            for key in sorted(scenario.status):
                if key not in outcome.status:
                    found.append(f"status has no {key}")
                elif outcome.status[key] != scenario.status[key]:
                    found.append(f"status {key} is {outcome.status[key]!r}, expected {scenario.status[key]!r}")
    return found
