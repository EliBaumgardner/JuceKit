"""Plugin and standalone artefact formats supported by JuceLoader."""

from dataclasses import dataclass
from pathlib import Path
from typing import Optional


@dataclass(frozen=True)
class Format:
    """Target and path metadata for a build format."""

    name: str
    target_suffix: str
    folder: str
    extension: str
    install_dir: Optional[Path]


FORMATS: dict[str, Format] = {
    "vst3": Format(
        "vst3",
        "VST3",
        "VST3",
        ".vst3",
        Path.home() / "Library" / "Audio" / "Plug-Ins" / "VST3",
    ),
    "au": Format(
        "au",
        "AU",
        "AU",
        ".component",
        Path.home() / "Library" / "Audio" / "Plug-Ins" / "Components",
    ),
    "standalone": Format(
        "standalone",
        "Standalone",
        "Standalone",
        ".app",
        None,
    ),
}

ALIASES: dict[str, str] = {
    "vst3": "vst3",
    "vst": "vst3",
    "au": "au",
    "component": "au",
    "audiounit": "au",
    "standalone": "standalone",
    "app": "standalone",
}

PLUGIN_FORMATS: tuple[str, ...] = ("vst3", "au")


def resolve_format(word: str) -> Optional[str]:
    """Resolve a format name or alias to its canonical format identifier."""
    return ALIASES.get(word.lower())
