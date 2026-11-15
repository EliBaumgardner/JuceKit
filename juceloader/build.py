"""CMake build invocation, artefact installation inspection and system cache refreshes."""

import os
import subprocess
from pathlib import Path
from typing import Optional

from juceloader import formats
from juceloader.errors import LoaderError


def build(build_dir: Path, target: str) -> None:
    """Run CMake to build the specified target streaming output to the terminal."""
    res = subprocess.run(["cmake", "--build", str(build_dir), "--target", target], check=False)
    if res.returncode != 0:
        raise LoaderError(f"build failed with exit code {res.returncode}")


def installed_copy(fmt: str, artefact: Path) -> Optional[Path]:
    """Return the destination path where the DAW expects the built plugin to be installed."""
    fmt_spec = formats.FORMATS.get(fmt)
    if fmt_spec is None or fmt_spec.install_dir is None:
        return None
    return fmt_spec.install_dir / artefact.name


def _newest_mtime(path: Path) -> float:
    """Return the newest modification timestamp of any file within the bundle path."""
    if not path.is_dir():
        return path.stat().st_mtime
    mtimes = [path.stat().st_mtime]
    for root, _, files in os.walk(str(path)):
        for name in files:
            try:
                mtimes.append(os.path.getmtime(os.path.join(root, name)))
            except OSError:
                pass
    return max(mtimes) if mtimes else 0.0


def install_warning(fmt: str, artefact: Path) -> Optional[str]:
    """Return a warning string if the installed copy of the plugin is missing or older than the built artefact."""
    copy = installed_copy(fmt, artefact)
    if copy is None:
        return None
    if not copy.exists():
        return f"installed copy missing at {copy}; DAW will load an older or missing copy. Ensure COPY_PLUGIN_AFTER_BUILD TRUE is set in juce_add_plugin."
    if _newest_mtime(copy) >= _newest_mtime(artefact):
        return None
    return f"installed copy at {copy} is older than built artefact; DAW will load an older copy. Ensure COPY_PLUGIN_AFTER_BUILD TRUE is set in juce_add_plugin."


def refresh_audio_units() -> None:
    """Kill AudioComponentRegistrar so macOS discovers newly built Audio Units."""
    subprocess.run(
        ["killall", "-9", "AudioComponentRegistrar"],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
        check=False,
    )
