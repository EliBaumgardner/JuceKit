"""A DAW that is an ordinary macOS application: found by bundle id, quit with its save dialog answered, opened with a session file."""

import json
import os
import plistlib
import subprocess
from pathlib import Path
from typing import Optional

from juceloader import appctl, native
from juceloader.daws.base import Daw, SessionHolding
from juceloader.errors import LoaderError
from juceloader.project import PluginCodes

CRASH_REPORTS_ENV = "JUCELOADER_CRASH_REPORTS"


def parse_version(version: str) -> tuple[int, ...]:
    """Convert a dotted version string into a tuple of integers."""
    parts = []
    words = version.split()
    for part in (words[0] if words else "").split("."):
        digits = "".join(ch for ch in part if ch.isdigit())
        parts.append(int(digits) if digits else 0)
    return tuple(parts)


class MacDaw(Daw):
    """Finding, quitting and opening a DAW through its bundle id, which every edition and version of it shares.

    A subclass names the bundle id, the name its process runs under (which its windows and crash reports carry),
    the pattern its app folders follow, the environment variable that can name a particular copy, the
    keystroke of its Don't Save button, and what follows a plugin's name in the title of its editor window. Reading and editing session files is left to it;
    by default a session is opened as it is and the plugin is added by hand.
    """

    bundle_id: str = ""
    process_name: str = ""
    app_glob: str = ""
    app_env: str = ""
    dont_save_key: str = "d"
    dont_save_command: bool = True
    plugin_window_suffix: str = ""
    pacing = appctl.Pacing()

    def find_app(self) -> Optional[Path]:
        """Locate the newest installed copy of the DAW application."""
        if self.app_env and os.environ.get(self.app_env):
            override = Path(os.environ[self.app_env])
            if override.exists():
                return override

        candidates: set[Path] = set()
        try:
            result = subprocess.run(
                ["mdfind", f"kMDItemCFBundleIdentifier == '{self.bundle_id}'"],
                capture_output=True,
                text=True,
                check=False,
            )
            if result.returncode == 0:
                candidates.update(Path(line.strip()) for line in result.stdout.splitlines() if line.strip())
        except OSError:
            pass
        for folder in (Path("/Applications"), Path.home() / "Applications"):
            if folder.is_dir():
                candidates.update(folder.glob(self.app_glob))

        best_app = None
        best_version: tuple[int, ...] = (-1,)
        for app in candidates:
            info_plist = app / "Contents" / "Info.plist"
            if not info_plist.is_file():
                continue
            try:
                with open(info_plist, "rb") as handle:
                    version = parse_version(str(plistlib.load(handle).get("CFBundleShortVersionString", "0")))
            except Exception:
                continue
            if version > best_version:
                best_version, best_app = version, app
        return best_app

    def is_running(self) -> bool:
        """Whether any edition or version of the DAW is running."""
        return appctl.bundle_running(self.bundle_id)

    def dismiss_save_dialog(self) -> None:
        """Answer the DAW's save dialog with Don't Save."""
        appctl.press_dont_save(self.bundle_id, self.dont_save_key, self.dont_save_command)

    def quit(self, timeout: float = 300.0) -> bool:
        """Ask the DAW to quit, answer its save dialog with Don't Save if it shows one, and wait until it closes."""
        if not self.is_running():
            return True
        print(f"quitting {self.title} (unsaved changes in the open session are discarded)")
        appctl.request_quit(f'application id "{self.bundle_id}"')
        return appctl.wait_for_quit(self.is_running, self.dismiss_save_dialog, timeout, self.pacing)

    def open(self, session: Optional[Path]) -> None:
        """Launch the DAW, optionally opening a session file."""
        app = self.find_app()
        if app is None:
            raise LoaderError(f"{self.title} is not installed")
        command = ["open", "-a", str(app)]
        if session is not None:
            command.append(str(session))
        subprocess.run(command, check=True)

    def crash_reports_since(self, since: float) -> list[str]:
        """The names of macOS crash reports for the DAW's process written at or after `since`."""
        folder = Path(os.environ.get(CRASH_REPORTS_ENV) or Path.home() / "Library" / "Logs" / "DiagnosticReports")
        if not folder.is_dir():
            return []
        reports = [path for path in folder.glob(f"{self.process_name}-*") if path.suffix in (".ips", ".crash")]
        return sorted(path.name for path in reports if path.stat().st_mtime >= since)

    def plugin_window(self, plugin_name: str) -> Optional[int]:
        """The window number of the first window of the DAW's process whose title starts with the plugin's name and the DAW's suffix."""
        found = json.loads(native.run_helper(["windows", self.process_name, f"{plugin_name}{self.plugin_window_suffix}"]))
        return found[0]["id"] if found else None

    def plugin_formats_in_session(self, session: Path, plugin_name: str, codes: Optional[PluginCodes]) -> SessionHolding:
        """A DAW whose sessions are not read holds nothing a run can see."""
        return SessionHolding(expected=codes)

    def install_plugin(self, session: Path, plugin_name: str, codes: Optional[PluginCodes], fmt: str) -> str:
        """A DAW whose sessions are not edited cannot be given the plugin."""
        raise LoaderError(f"{self.title} sessions cannot be edited; add {plugin_name} to the session by hand and save it")
