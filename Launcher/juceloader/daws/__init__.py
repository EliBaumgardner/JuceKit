"""Supported digital audio workstation adapters and discovery."""

from pathlib import Path
from typing import Optional

from juceloader.daws.ableton import Ableton
from juceloader.daws.base import Daw
from juceloader.daws.logic import Logic
from juceloader.daws.reaper import Reaper

ADAPTERS: dict[str, type] = {
    "ableton": Ableton,
    "logic": Logic,
    "reaper": Reaper,
}


def resolve_daw(word: str) -> Optional[str]:
    """Resolve a DAW name or alias to its canonical adapter name."""
    word_lower = word.lower()
    for name, adapter_cls in ADAPTERS.items():
        if word_lower == name.lower():
            return name
        for alias in adapter_cls.aliases:
            if word_lower == alias.lower():
                return name
    return None


def get(name: str) -> Daw:
    """Return an instantiated DAW adapter for the given canonical name."""
    if name not in ADAPTERS:
        raise KeyError(f"unknown DAW adapter: {name}")
    return ADAPTERS[name]()


def installed() -> list[str]:
    """Return canonical names of all installed DAWs in ADAPTERS order."""
    result = []
    for name, adapter_cls in ADAPTERS.items():
        if adapter_cls().find_app() is not None:
            result.append(name)
    return result


def for_session(path: Path) -> Optional[str]:
    """Return the canonical DAW name whose session extension matches the file."""
    suffix = Path(path).suffix.lower()
    for name, adapter_cls in ADAPTERS.items():
        for ext in adapter_cls.session_extensions:
            if suffix == ext.lower():
                return name
    return None
