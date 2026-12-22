"""Base class and common interface for digital audio workstation adapters."""

from dataclasses import dataclass, field
from pathlib import Path
from typing import Optional

from juceloader.config import TestSettings
from juceloader.errors import LoaderError
from juceloader.project import PluginCodes


@dataclass
class SessionHolding:
    """What a session holds of one plugin: the formats that will load, and the ones saved under an identity the build no longer has."""

    loadable: set[str] = field(default_factory=set)
    stale: dict[str, PluginCodes] = field(default_factory=dict)
    expected: Optional[PluginCodes] = None


@dataclass(frozen=True)
class LoadVerdict:
    """What a DAW reported about loading a plugin from a session: whether it loaded, and a line saying so."""

    loaded: bool
    text: str


class Daw:
    """Interface implemented by all DAW adapters."""

    name: str = ""
    aliases: tuple[str, ...] = ()
    title: str = ""
    session_extensions: tuple[str, ...] = ()
    formats: tuple[str, ...] = ()
    editable_formats: tuple[str, ...] = ()
    checked_formats: tuple[str, ...] = ()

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

    def plugin_formats_in_session(self, session: Path, plugin_name: str, codes: Optional[PluginCodes]) -> SessionHolding:
        """Return the formats of the named plugin the session holds, telling apart those whose saved identity matches the build's codes."""
        raise NotImplementedError

    def install_plugin(self, session: Path, plugin_name: str, codes: Optional[PluginCodes], fmt: str) -> str:
        """Edit the session file so it holds an instance of the plugin that loads with the build's codes; returns a line saying what changed."""
        raise NotImplementedError

    def watch_load(self) -> object:
        """Note where the DAW's log stands, before it is opened, so confirm_load reads only what the DAW writes after."""
        raise NotImplementedError

    def confirm_load(self, watch: object, plugin_name: str, codes: Optional[PluginCodes], timeout: float) -> Optional[LoadVerdict]:
        """Wait up to timeout seconds for the DAW to report loading the plugin; None when it reported nothing either way."""
        raise NotImplementedError

    def start_playback(self, settings: TestSettings) -> str:
        """Start the DAW's transport for a test; returns a line saying how it was started."""
        raise LoaderError(f"run-plugin test cannot start {self.title}'s transport yet")

    def stop_playback(self, settings: TestSettings) -> None:
        """Stop the DAW's transport after a test."""
        raise LoaderError(f"run-plugin test cannot stop {self.title}'s transport yet")

    def log_errors_since(self, watch: object, plugin_name: str) -> list[str]:
        """The error lines naming the plugin that the DAW logged since watch_load; none for a DAW whose log is not read."""
        return []

    def crash_reports_since(self, since: float) -> list[str]:
        """The names of the DAW's crash reports written since the given time."""
        raise NotImplementedError

    def plugin_window(self, plugin_name: str) -> Optional[int]:
        """The window number of the plugin's editor window in the DAW, or None when none is open."""
        raise NotImplementedError
