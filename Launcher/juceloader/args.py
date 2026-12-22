"""Command-line argument parsing for run-plugin."""

import math
from dataclasses import dataclass
from typing import Optional

from juceloader import daws, formats
from juceloader.errors import UsageError


_INIT_STRING_FLAGS = {
    "--set": "set_path",
    "--build-dir": "build_dir",
    "--remote-port": "remote_port",
    "--probe-port": "probe_port",
    "--output-port": "output_port",
    "--app": "app_target",
    "--app-args": "app_args",
    "--app-project": "app_project",
}
_INIT_NOTE_FLAGS = {
    "--play-note": "play_note",
    "--stop-note": "stop_note",
}
_INIT_VALUE_FLAGS = set(_INIT_STRING_FLAGS) | set(_INIT_NOTE_FLAGS) | {"--daw", "--format"}


@dataclass
class Request:
    """Parsed command-line request."""

    command: str = "run"
    project: Optional[str] = None
    daw: Optional[str] = None
    format: Optional[str] = None
    build_config: Optional[str] = None
    build_dir: Optional[str] = None
    set_path: Optional[str] = None
    topic: Optional[str] = None
    build: bool = True
    scenario: Optional[str] = None
    seconds: Optional[float] = None
    save_state: Optional[str] = None
    play_note: Optional[int] = None
    stop_note: Optional[int] = None
    remote_port: Optional[str] = None
    probe_port: Optional[str] = None
    output_port: Optional[str] = None
    app_target: Optional[str] = None
    app_args: Optional[str] = None
    app_project: Optional[str] = None
    tool_args: Optional[list[str]] = None


def _parse_tool(words: list[str]) -> Request:
    """Parse the words after tool: a project, debug or release, --no-build, and after -- the arguments to give the app."""
    req = Request(command="tool")
    for idx, word in enumerate(words):
        lowered = word.lower()
        if word == "--":
            req.tool_args = words[idx + 1:]
            break
        if lowered == "--no-build":
            req.build = False
        elif word.startswith("-"):
            raise UsageError(f"unrecognised option '{word}'")
        elif lowered in ("debug", "release"):
            if req.build_config is not None:
                raise UsageError(f"conflicting build configurations: '{req.build_config}' and '{word}'")
            req.build_config = lowered
        elif req.project is None:
            req.project = word
        else:
            raise UsageError(f"conflicting projects: '{req.project}' and '{word}'")
    return req


def _parse_quit(words: list[str]) -> Request:
    """Parse the words after quit: one DAW, or standalone and optionally the project whose standalone app to close."""
    req = Request(command="quit")
    for word in words:
        if formats.resolve_format(word.lower()) == "standalone":
            req.format = "standalone"
        elif daws.resolve_daw(word.lower()) is not None:
            if req.daw is not None:
                raise UsageError(f"quit takes one DAW, not '{req.daw}' and '{word}'")
            req.daw = daws.resolve_daw(word.lower())
        elif req.project is None:
            req.project = word
        else:
            raise UsageError(f"conflicting projects: '{req.project}' and '{word}'")
    if req.format == "standalone" and req.daw is not None:
        raise UsageError("quit takes a DAW or standalone, not both")
    if req.format is None and req.project is not None:
        known = ", ".join(sorted(daws.ADAPTERS.keys()))
        raise UsageError(f"unknown DAW '{req.project}'; known DAWs: {known} (or 'standalone [project]')")
    return req


def _parse_run_words(req: Request, words: list[str], allow_test: bool) -> None:
    """Populate a run/show/test Request from command-line words."""
    idx = 0
    while idx < len(words):
        word = words[idx]
        w_lower = word.lower()
        if w_lower == "--no-build":
            req.build = False
            idx += 1
        elif allow_test and w_lower in ("--seconds", "--save-state"):
            if idx + 1 >= len(words):
                raise UsageError(f"flag '{word}' requires a value")
            val = words[idx + 1]
            if w_lower == "--seconds":
                try:
                    seconds = float(val)
                except ValueError:
                    raise UsageError(f"{word} must be a positive number, not '{val}'")
                if not math.isfinite(seconds) or seconds <= 0:
                    raise UsageError(f"{word} must be a positive number, not '{val}'")
                req.seconds = seconds
            else:
                req.save_state = val
            idx += 2
        elif word.startswith("-"):
            raise UsageError(f"unrecognised option '{word}'")
        elif allow_test and w_lower.endswith(".json"):
            if req.scenario is not None:
                raise UsageError(f"conflicting scenarios: '{req.scenario}' and '{word}'")
            req.scenario = word
            idx += 1
        elif w_lower in ("debug", "release"):
            if req.build_config is not None:
                raise UsageError(f"conflicting build configurations: '{req.build_config}' and '{word}'")
            req.build_config = w_lower
            idx += 1
        elif formats.resolve_format(w_lower) is not None:
            resolved_format = formats.resolve_format(w_lower)
            if req.format is not None:
                raise UsageError(f"conflicting formats: '{req.format}' and '{word}'")
            req.format = resolved_format
            idx += 1
        elif daws.resolve_daw(w_lower) is not None:
            resolved_daw = daws.resolve_daw(w_lower)
            if req.daw is not None:
                raise UsageError(f"conflicting DAWs: '{req.daw}' and '{word}'")
            req.daw = resolved_daw
            idx += 1
        else:
            if req.project is not None:
                raise UsageError(f"conflicting projects: '{req.project}' and '{word}'")
            req.project = word
            idx += 1


def parse(words: list[str]) -> Request:
    """Parse command-line argument words into a Request."""
    if not words:
        return Request(command="run")

    first = words[0].lower()
    if first in ("help", "--help", "-h"):
        topic = words[1] if len(words) > 1 else None
        return Request(command="help", topic=topic)

    if first == "init":
        req = Request(command="init")
        idx = 1
        while idx < len(words):
            arg = words[idx]
            if arg in _INIT_VALUE_FLAGS:
                if idx + 1 >= len(words):
                    raise UsageError(f"flag '{arg}' requires a value")
                val = words[idx + 1]
                if arg in _INIT_STRING_FLAGS:
                    setattr(req, _INIT_STRING_FLAGS[arg], val)
                elif arg in _INIT_NOTE_FLAGS:
                    try:
                        note = int(val)
                    except ValueError:
                        raise UsageError(f"{arg} must be a MIDI note 0-127, not '{val}'")
                    if not 0 <= note <= 127:
                        raise UsageError(f"{arg} must be a MIDI note 0-127, not '{val}'")
                    setattr(req, _INIT_NOTE_FLAGS[arg], note)
                elif arg == "--daw":
                    resolved_daw = daws.resolve_daw(val)
                    if resolved_daw is None:
                        known = ", ".join(sorted(daws.ADAPTERS.keys()))
                        raise UsageError(f"unknown DAW '{val}'; known DAWs: {known}")
                    req.daw = resolved_daw
                elif arg == "--format":
                    resolved_fmt = formats.resolve_format(val)
                    if resolved_fmt is None:
                        raise UsageError(f"unknown format '{val}'")
                    req.format = resolved_fmt
                idx += 2
            else:
                raise UsageError(f"unrecognised option '{arg}'")
        return req

    if first == "quit":
        return _parse_quit(words[1:])

    if first == "tool":
        return _parse_tool(words[1:])

    if first == "set":
        if len(words) < 2:
            raise UsageError("missing session file for set")
        proj = words[2] if len(words) > 2 else None
        if len(words) > 3:
            raise UsageError("too many arguments for set")
        val = "" if words[1].lower() == "none" else words[1]
        return Request(command="set", set_path=val, project=proj)

    if first in ("run", "show", "test"):
        command = first
        remaining = words[1:]
    else:
        command = "run"
        remaining = words

    req = Request(command=command)
    _parse_run_words(req, remaining, allow_test=(command == "test"))
    return req
