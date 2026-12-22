"""Launch history tracking and DAW usage statistics."""

import datetime
import os
import shutil
from pathlib import Path
from typing import Optional


def _state_dir() -> Path:
    """Return the directory where JuceLoader state files are kept."""
    if os.environ.get("JUCELOADER_STATE_HOME"):
        return Path(os.environ["JUCELOADER_STATE_HOME"])
    if os.environ.get("XDG_STATE_HOME"):
        return Path(os.environ["XDG_STATE_HOME"]) / "juceloader"
    return Path.home() / ".local" / "state" / "juceloader"


def record(root: Path, daw: str, fmt: str) -> None:
    """Append a launch record to launches.tsv in the state folder."""
    state_dir = _state_dir()
    state_dir.mkdir(parents=True, exist_ok=True)
    tsv_path = state_dir / "launches.tsv"
    timestamp = datetime.datetime.now(datetime.timezone.utc).isoformat()
    line = f"{timestamp}\t{root.resolve()}\t{daw}\t{fmt}\n"
    with open(tsv_path, "a", encoding="utf-8") as handle:
        handle.write(line)


def backup_session(root: Path, session: Path) -> Path:
    """Copy a session file into the state folder's backups, named for the project and the time, and return the copy."""
    backup_dir = _state_dir() / "backups"
    backup_dir.mkdir(parents=True, exist_ok=True)
    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    copy_path = backup_dir / f"{root.name}-{stamp}{session.suffix}"
    shutil.copy2(session, copy_path)
    return copy_path


def test_folder(root: Path) -> Path:
    """Make and return a fresh folder for one test run's report and screenshot, named for the project and the time."""
    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    folder = _state_dir() / "tests" / root.name / stamp
    folder.mkdir(parents=True, exist_ok=True)
    return folder


def most_used_daw(root: Path) -> Optional[str]:
    """Return the DAW used most frequently for the project, breaking ties by recency."""
    tsv_path = _state_dir() / "launches.tsv"
    if not tsv_path.is_file():
        return None

    target_root = str(root.resolve())
    counts: dict[str, int] = {}
    recency: dict[str, int] = {}
    index = 0

    with open(tsv_path, "r", encoding="utf-8") as handle:
        for line in handle:
            parts = line.strip().split("\t")
            if len(parts) >= 4:
                _, record_root, daw, _ = parts[:4]
                if record_root == target_root:
                    counts[daw] = counts.get(daw, 0) + 1
                    recency[daw] = index
                    index += 1

    if not counts:
        return None

    return max(counts.keys(), key=lambda d: (counts[d], recency[d]))
