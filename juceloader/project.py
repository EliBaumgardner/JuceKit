"""Project structure, build directory discovery, plugin detection and format selection."""

import json
import re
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
class App:
    """A built application bundle that is not a plugin's standalone copy, and the CMake target that makes it."""

    target: str
    path: Path


@dataclass
class Plugin:
    """JUCE plugin target and its built artefacts."""

    target: str
    product: str
    built: dict[str, Path]
    formats: set[str]


@dataclass(frozen=True)
class PluginCodes:
    """The manufacturer code and plugin code JUCE builds a plugin's identity from."""

    manufacturer: int
    plugin: int

    def text(self) -> str:
        """Return the two codes as the four-character words they were given as, or as hex when they are not text."""
        words = []
        for code in (self.manufacturer, self.plugin):
            raw = code.to_bytes(4, "big")
            if all(32 <= byte < 127 for byte in raw):
                words.append(raw.decode("ascii"))
            else:
                words.append(f"0x{code:08x}")
        return "/".join(words)


MANUFACTURER_DEFINE = re.compile(r"JucePlugin_ManufacturerCode=(0[xX][0-9a-fA-F]+|[0-9]+)")
PLUGIN_DEFINE = re.compile(r"JucePlugin_PluginCode=(0[xX][0-9a-fA-F]+|[0-9]+)")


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


def find_apps(build_dir: Path) -> list[App]:
    """Find the built applications in a build folder: bundles beside the cache, and bundles directly under a target's artefact configuration folder."""
    apps = []
    if not build_dir.is_dir():
        return apps
    for entry in build_dir.iterdir():
        if entry.is_dir() and entry.suffix == ".app":
            apps.append(App(target=entry.stem, path=entry))
        elif entry.is_dir() and entry.name.endswith("_artefacts"):
            target = entry.name[:-len("_artefacts")]
            for config_dir in entry.iterdir():
                if not config_dir.is_dir():
                    continue
                for item in config_dir.iterdir():
                    if item.is_dir() and item.suffix == ".app":
                        apps.append(App(target=target, path=item))
    apps.sort(key=lambda app: app.target)
    return apps


def _codes_in(text: str) -> Optional[PluginCodes]:
    """Read the two JUCE plugin code defines out of a compiler command or a defines line."""
    manufacturer = MANUFACTURER_DEFINE.search(text)
    plugin = PLUGIN_DEFINE.search(text)
    if manufacturer is None or plugin is None:
        return None
    values = []
    for match in (manufacturer, plugin):
        digits = match.group(1)
        if digits.lower().startswith("0x"):
            values.append(int(digits, 16))
        else:
            values.append(int(digits, 10))
    return PluginCodes(manufacturer=values[0], plugin=values[1])


def _codes_from_compile_commands(build_dir: Path, target: str) -> Optional[PluginCodes]:
    """Read the codes from the target's entries in compile_commands.json."""
    try:
        entries = json.loads((build_dir / "compile_commands.json").read_text())
    except (OSError, ValueError):
        return None
    prefix = f"CMakeFiles/{target}.dir/"
    for entry in entries:
        if str(entry.get("output", "")).startswith(prefix):
            codes = _codes_in(str(entry.get("command", "")))
            if codes is not None:
                return codes
    return None


def _codes_from_ninja(build_dir: Path, target: str) -> Optional[PluginCodes]:
    """Read the codes from the DEFINES of the target's compile statements in build.ninja."""
    try:
        lines = (build_dir / "build.ninja").read_text().splitlines()
    except OSError:
        return None
    prefix = f"build CMakeFiles/{target}.dir/"
    inside = False
    for line in lines:
        if line.startswith("build "):
            inside = line.startswith(prefix)
        elif inside and line.lstrip().startswith("DEFINES ="):
            codes = _codes_in(line)
            if codes is not None:
                return codes
    return None


def _codes_from_flags(build_dir: Path, target: str) -> Optional[PluginCodes]:
    """Read the codes from the target's flags.make, which Makefile generators write."""
    try:
        text = (build_dir / "CMakeFiles" / f"{target}.dir" / "flags.make").read_text()
    except OSError:
        return None
    return _codes_in(text)


def read_codes(build_dir: Path, target: str) -> Optional[PluginCodes]:
    """Return the manufacturer and plugin codes the build folder configures for a plugin target, or None when it records none."""
    for reader in (_codes_from_compile_commands, _codes_from_ninja, _codes_from_flags):
        codes = reader(build_dir, target)
        if codes is not None:
            return codes
    return None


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
