"""Where JuceLoader keeps what it writes between runs."""

import os
from pathlib import Path


def state_dir() -> Path:
    """Return the directory where JuceLoader state files are kept."""
    if os.environ.get("JUCELOADER_STATE_HOME"):
        return Path(os.environ["JUCELOADER_STATE_HOME"])
    if os.environ.get("XDG_STATE_HOME"):
        return Path(os.environ["XDG_STATE_HOME"]) / "juceloader"
    return Path.home() / ".local" / "state" / "juceloader"
