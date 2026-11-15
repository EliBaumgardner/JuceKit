"""Project configuration storage outside the project repository."""

import configparser
import hashlib
import os
from dataclasses import dataclass
from pathlib import Path
from typing import Optional

from juceloader import project


@dataclass
class ProjectConfig:
    """Project configuration settings stored outside the repository."""

    root: Path
    plugin_target: Optional[str] = None
    plugin_name: Optional[str] = None
    build_dir: Optional[Path] = None
    format: Optional[str] = None
    daw: Optional[str] = None
    dev_set: Optional[Path] = None


def _projects_dir() -> Path:
    """Return the directory containing project configuration files."""
    if os.environ.get("JUCELOADER_CONFIG_HOME"):
        base = Path(os.environ["JUCELOADER_CONFIG_HOME"])
    elif os.environ.get("XDG_CONFIG_HOME"):
        base = Path(os.environ["XDG_CONFIG_HOME"]) / "juceloader"
    else:
        base = Path.home() / ".config" / "juceloader"
    return base / "projects"


def _read_config(path: Path) -> Optional[ProjectConfig]:
    """Parse a single project configuration INI file."""
    parser = configparser.ConfigParser()
    try:
        parser.read(str(path), encoding="utf-8")
        if not parser.has_section("project") or not parser.has_option("project", "root"):
            return None
        root_path = Path(parser.get("project", "root")).resolve()
        plugin_target = parser.get("project", "plugin_target", fallback=None)
        plugin_name = parser.get("project", "plugin_name", fallback=None)
        build_dir = Path(parser.get("project", "build_dir")).resolve() if parser.has_option("project", "build_dir") else None
        fmt = parser.get("project", "format", fallback=None)
        daw = parser.get("project", "daw", fallback=None)
        dev_set = Path(parser.get("project", "dev_set")).resolve() if parser.has_option("project", "dev_set") else None
        return ProjectConfig(
            root=root_path,
            plugin_target=plugin_target,
            plugin_name=plugin_name,
            build_dir=build_dir,
            format=fmt,
            daw=daw,
            dev_set=dev_set,
        )
    except Exception:
        return None


def save(cfg: ProjectConfig) -> None:
    """Save or update project configuration to its external INI file."""
    projects_dir = _projects_dir()
    projects_dir.mkdir(parents=True, exist_ok=True)
    resolved_root = cfg.root.resolve()

    target_file = None
    for item in projects_dir.glob("*.ini"):
        existing = _read_config(item)
        if existing and existing.root == resolved_root:
            target_file = item
            break

    if target_file is None:
        base_name = project.normalise(cfg.root.name)
        primary = projects_dir / f"{base_name}.ini"
        if not primary.exists():
            target_file = primary
        else:
            existing = _read_config(primary)
            if existing and existing.root == resolved_root:
                target_file = primary
            else:
                digest = hashlib.sha256(str(resolved_root).encode("utf-8")).hexdigest()[:8]
                target_file = projects_dir / f"{base_name}-{digest}.ini"

    parser = configparser.ConfigParser()
    parser.add_section("project")
    parser.set("project", "root", str(resolved_root))
    if cfg.plugin_target is not None:
        parser.set("project", "plugin_target", cfg.plugin_target)
    if cfg.plugin_name is not None:
        parser.set("project", "plugin_name", cfg.plugin_name)
    if cfg.build_dir is not None:
        parser.set("project", "build_dir", str(cfg.build_dir.resolve()))
    if cfg.format is not None:
        parser.set("project", "format", cfg.format)
    if cfg.daw is not None:
        parser.set("project", "daw", cfg.daw)
    if cfg.dev_set is not None:
        parser.set("project", "dev_set", str(cfg.dev_set.resolve()))

    with open(target_file, "w", encoding="utf-8") as handle:
        parser.write(handle)


def load(root: Path) -> Optional[ProjectConfig]:
    """Load configuration for the project matching the resolved root path."""
    projects_dir = _projects_dir()
    if not projects_dir.is_dir():
        return None
    resolved = root.resolve()
    for item in projects_dir.glob("*.ini"):
        cfg = _read_config(item)
        if cfg and cfg.root == resolved:
            return cfg
    return None


def all_projects() -> list[ProjectConfig]:
    """Return all stored project configurations."""
    projects_dir = _projects_dir()
    if not projects_dir.is_dir():
        return []
    seen = set()
    result = []
    for item in sorted(projects_dir.glob("*.ini")):
        cfg = _read_config(item)
        if cfg and cfg.root not in seen:
            seen.add(cfg.root)
            result.append(cfg)
    return result


def find_by_name(name: str) -> Optional[ProjectConfig]:
    """Find a project configuration by matching the normalised folder name."""
    target_norm = project.normalise(name)
    for cfg in all_projects():
        if project.normalise(cfg.root.name) == target_norm:
            return cfg
    return None
