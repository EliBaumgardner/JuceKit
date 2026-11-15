"""Command-line argument parsing for run-plugin."""

from dataclasses import dataclass
from typing import Optional

from juceloader import daws, formats
from juceloader.errors import UsageError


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
            if arg in ("--set", "--daw", "--format", "--build-dir"):
                if idx + 1 >= len(words):
                    raise UsageError(f"flag '{arg}' requires a value")
                val = words[idx + 1]
                if arg == "--set":
                    req.set_path = val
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
                elif arg == "--build-dir":
                    req.build_dir = val
                idx += 2
            else:
                raise UsageError(f"unrecognised option '{arg}'")
        return req

    if first == "set":
        if len(words) < 2:
            raise UsageError("missing session file for set")
        val = "" if words[1].lower() == "none" else words[1]
        proj = words[2] if len(words) > 2 else None
        if len(words) > 3:
            raise UsageError("too many arguments for set")
        return Request(command="set", set_path=val, project=proj)

    if first in ("run", "show"):
        command = first
        remaining = words[1:]
    else:
        command = "run"
        remaining = words

    req = Request(command=command)
    for word in remaining:
        w_lower = word.lower()
        if w_lower == "--no-build":
            req.build = False
        elif word.startswith("-"):
            raise UsageError(f"unrecognised option '{word}'")
        elif w_lower in ("debug", "release"):
            if req.build_config is not None:
                raise UsageError(f"conflicting build configurations: '{req.build_config}' and '{word}'")
            req.build_config = w_lower
        elif formats.resolve_format(w_lower) is not None:
            resolved_format = formats.resolve_format(w_lower)
            if req.format is not None:
                raise UsageError(f"conflicting formats: '{req.format}' and '{word}'")
            req.format = resolved_format
        elif daws.resolve_daw(w_lower) is not None:
            resolved_daw = daws.resolve_daw(w_lower)
            if req.daw is not None:
                raise UsageError(f"conflicting DAWs: '{req.daw}' and '{word}'")
            req.daw = resolved_daw
        else:
            if req.project is not None:
                raise UsageError(f"conflicting projects: '{req.project}' and '{word}'")
            req.project = word

    return req
