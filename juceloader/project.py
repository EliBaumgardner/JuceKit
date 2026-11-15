"""Project structure, build directory discovery, plugin detection and format selection."""

import subprocess
from dataclasses import dataclass
from pathlib import Path
from typing import Optional

from juceloader import formats
from juceloader.errors import LoaderError


def normalise(name: str) -> str:
    """Return a lower-case string stripped of spaces, hyphens and underscores."""
    return "".join(ch for ch in name.lower() if ch not in (" ", "-", "_"))


def find_root(start: Path) -> Optional[Path]:
    """Find the top-level git repository root containing the start directory."""
    try:
        super_res = subprocess.run(
            ["git", "-C", str(start), "rev-parse", "--show-superproject-working-tree"],
            capture_output=True,
            text=True,
            check=False,
        )
        if super_res.returncode == 0 and super_res.stdout.strip():
            return Path(super_res.stdout.strip()).resolve()

        top_res = subprocess.run(
            ["git", "-C", str(start), "rev-parse", "--show-toplevel"],
            capture_output=True,
            text=True,
            check=False,
        )
        if top_res.returncode == 0 and top_res.stdout.strip():
            return Path(top_res.stdout.strip()).resolve()

        return None
    except OSError:
        return None


def _is_build_dir(path: Path) -> bool:
    """Check whether a folder contains CMakeCache.txt."""
    return (path / "CMakeCache.txt").is_file()


def find_build_dir(
    root: Path,
    build_config: Optional[str] = None,
    override: Optional[Path] = None,
) -> Optional[Path]:
    """Locate the CMake build directory for the project."""
    if override is not None:
        candidate = override if override.is_absolute() else root / override
        return candidate if _is_build_dir(candidate) else None

    if build_config is not None:
        candidate = root / f"cmake-build-{build_config.lower()}"
        return candidate if _is_build_dir(candidate) else None

    debug_dir = root / "cmake-build-debug"
    if _is_build_dir(debug_dir):
        return debug_dir

    release_dir = root / "cmake-build-release"
    if _is_build_dir(release_dir):
        return release_dir

    other_candidates = []
    if root.is_dir():
        for item in root.glob("cmake-build-*"):
            if item.is_dir() and item.name not in ("cmake-build-debug", "cmake-build-release"):
                if _is_build_dir(item):
                    other_candidates.append(item)
    if other_candidates:
        other_candidates.sort(key=lambda p: p.name)
        return other_candidates[0]

    build_dir = root / "build"
    if _is_build_dir(build_dir):
        return build_dir

    return None


@dataclass
class Plugin:
    """JUCE plugin target and its built artefacts."""

    target: str
    product: str
    built: dict[str, Path]
    formats: set[str]


def targets_from_cmake(build_dir: Path) -> dict[str, set[str]]:
    """Query CMake for available targets matching plugin format suffixes."""
    suffix_map = {fmt_spec.target_suffix: name for name, fmt_spec in formats.FORMATS.items()}
    try:
        res = subprocess.run(
            ["cmake", "--build", str(build_dir), "--target", "help"],
            capture_output=True,
            text=True,
            check=False,
        )
        if res.returncode != 0:
            return {}
        result: dict[str, set[str]] = {}
        for line in res.stdout.splitlines():
            for token in line.strip().split():
                cleaned = token.strip(". :")
                last_sep = cleaned.rfind("_")
                if last_sep != -1:
                    target_name = cleaned[:last_sep]
                    suffix = cleaned[last_sep + 1:]
                    if suffix in suffix_map and target_name:
                        result.setdefault(target_name, set()).add(suffix_map[suffix])
        return result
    except Exception:
        return {}


def find_plugins(build_dir: Path) -> list[Plugin]:
    """Find all JUCE plugins present in the given build directory."""
    artefacts_suffix = "_artefacts"
    plugins = []
    if build_dir.is_dir():
        for entry in build_dir.iterdir():
            if entry.is_dir() and entry.name.endswith(artefacts_suffix):
                target = entry.name[:-len(artefacts_suffix)]
                built: dict[str, tuple[float, Path]] = {}
                product = None
                for config_dir in entry.iterdir():
                    if not config_dir.is_dir():
                        continue
                    for fmt_name, fmt_spec in formats.FORMATS.items():
                        fmt_dir = config_dir / fmt_spec.folder
                        if fmt_dir.is_dir():
                            for item in fmt_dir.iterdir():
                                if item.name.endswith(fmt_spec.extension):
                                    product = item.name[:-len(fmt_spec.extension)]
                                    mtime = item.stat().st_mtime
                                    if fmt_name not in built or mtime > built[fmt_name][0]:
                                        built[fmt_name] = (mtime, item)
                if built and product is not None:
                    resolved_built = {k: v[1] for k, v in built.items()}
                    plugins.append(
                        Plugin(
                            target=target,
                            product=product,
                            built=resolved_built,
                            formats=set(resolved_built.keys()),
                        )
                    )

    plugins.sort(key=lambda p: p.target)
    if not plugins:
        cmake_targets = targets_from_cmake(build_dir)
        for tgt in sorted(cmake_targets.keys()):
            plugins.append(
                Plugin(
                    target=tgt,
                    product=tgt,
                    built={},
                    formats=set(cmake_targets[tgt]),
                )
            )

    return plugins


def choose_format(available: set[str], requested: Optional[str]) -> str:
    """Select the best format from available options according to preference rules."""
    if not available:
        raise LoaderError("no formats available in project")

    if requested is not None:
        if requested not in available:
            available_str = ", ".join(sorted(available))
            raise LoaderError(f"project does not build '{requested}'; available formats: {available_str}")
        return requested

    if "vst3" in available:
        return "vst3"

    plugin_fmts = available.intersection(formats.PLUGIN_FORMATS)
    if len(plugin_fmts) == 1:
        return next(iter(plugin_fmts))

    if available == {"standalone"}:
        return "standalone"

    available_str = ", ".join(sorted(available))
    raise LoaderError(f"cannot choose format from: {available_str}")
