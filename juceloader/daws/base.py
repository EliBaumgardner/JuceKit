"""Base class and common interface for digital audio workstation adapters."""

from dataclasses import dataclass, field
from pathlib import Path
from typing import Optional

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
