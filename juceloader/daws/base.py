"""Base class and common interface for digital audio workstation adapters."""

from pathlib import Path
from typing import Optional


class Daw:
    """Interface implemented by all DAW adapters."""

    name: str = ""
    aliases: tuple[str, ...] = ()
    title: str = ""
    session_extensions: tuple[str, ...] = ()
    formats: tuple[str, ...] = ()

    def find_app(self) -> Optional[Path]:
        """Locate the newest installed copy of the DAW application."""
        raise NotImplementedError

    def is_running(self) -> bool:
        """Check whether the DAW application process is currently running."""
        raise NotImplementedError

    def quit(self, timeout: float) -> bool:
        """Request the DAW to quit and wait up to timeout seconds for it to exit."""
        raise NotImplementedError

    def open(self, session: Optional[Path]) -> None:
        """Start the DAW with an optional session file or open a new empty session."""
        raise NotImplementedError

    def plugin_formats_in_session(self, session: Path, plugin_name: str) -> set[str]:
        """Return the formats of the named plugin already present in the session."""
        raise NotImplementedError

    def integration_present(self) -> bool:
        """Check whether the DAW integration script file is present on disk."""
        raise NotImplementedError

    def integration_installed(self) -> bool:
        """Check whether the DAW integration script is installed and up to date."""
        raise NotImplementedError

    def install_integration(self) -> list[str]:
        """Install the DAW integration script and return instructions for the user."""
        raise NotImplementedError

    def request_load(self, plugin_name: str, fmt: str) -> str:
        """Leave a request for the integration to load a plugin track and return its id."""
        raise NotImplementedError

    def wait_for_reply(self, request_id: str, timeout: float) -> Optional[dict]:
        """Wait for the integration to reply to a load request and return the reply dictionary."""
        raise NotImplementedError
