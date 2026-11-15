"""Ableton Live DAW adapter and session format inspection."""

import gzip
import json
import os
import plistlib
import subprocess
import time
import uuid
import xml.etree.ElementTree as ET
from pathlib import Path
from typing import Optional

from juceloader.daws.base import Daw
from juceloader.errors import LoaderError

BUNDLE_ID = "com.ableton.live"


def plugin_formats_in_session(path: Path, plugin_name: str) -> set[str]:
    """Inspect a Live set file and return the formats of the named plugin it contains."""
    try:
        source = gzip.open(path, "rb")
    except Exception as err:
        raise LoaderError(f"cannot open Live set {path}: {err}")

    found: set[str] = set()
    table = {
        "Vst3PluginInfo": ("Name", "vst3"),
        "AuPluginInfo": ("Name", "au"),
        "VstPluginInfo": ("PlugName", "vst"),
    }
    target_name = plugin_name.lower()
    try:
        for event, elem in ET.iterparse(source, events=("end",)):
            if elem.tag == "PluginDesc":
                for child in elem:
                    info = table.get(child.tag)
                    if info is not None:
                        tag_name, fmt = info
                        for sub in child:
                            if sub.tag == tag_name:
                                if sub.attrib.get("Value", "").lower() == target_name:
                                    found.add(fmt)
                elem.clear()
    except Exception as err:
        raise LoaderError(f"cannot parse Live set {path}: {err}")
    finally:
        source.close()

    return found


def _parse_version(version_str: str) -> tuple[int, ...]:
    """Convert a dotted version string into a tuple of integers."""
    parts = []
    for part in version_str.split("."):
        digits = "".join(ch for ch in part if ch.isdigit())
        parts.append(int(digits) if digits else 0)
    return tuple(parts)


def _exchange_folder() -> Path:
    """Return the folder used to exchange requests and replies with Live."""
    if os.environ.get("JUCELOADER_EXCHANGE_DIR"):
        return Path(os.environ["JUCELOADER_EXCHANGE_DIR"])
    return Path.home() / "Library" / "Application Support" / "JuceLoader" / "ableton"


def _user_library_folder() -> Path:
    """Return the Ableton Live User Library folder."""
    if os.environ.get("JUCELOADER_ABLETON_USER_LIBRARY"):
        return Path(os.environ["JUCELOADER_ABLETON_USER_LIBRARY"])
    return Path.home() / "Music" / "Ableton" / "User Library"


def _script_source() -> Path:
    """Return the path to the bundled JuceLoader remote script source file."""
    return Path(__file__).resolve().parent.parent.parent / "integrations" / "ableton" / "JuceLoader" / "__init__.py"


def _script_target() -> Path:
    """Return the destination path for the JuceLoader remote script in User Library."""
    return _user_library_folder() / "Remote Scripts" / "JuceLoader" / "__init__.py"


class Ableton(Daw):
    """DAW adapter for Ableton Live."""

    name = "ableton"
    aliases = ("ableton", "live", "abletonlive")
    title = "Ableton Live"
    session_extensions = (".als",)
    formats = ("vst3", "au")

    def plugin_formats_in_session(self, session: Path, plugin_name: str) -> set[str]:
        """Return the formats of the named plugin already present in the session."""
        return plugin_formats_in_session(session, plugin_name)

    def find_app(self) -> Optional[Path]:
        """Locate the newest installed copy of Ableton Live."""
        if os.environ.get("JUCELOADER_ABLETON_APP"):
            override = Path(os.environ["JUCELOADER_ABLETON_APP"])
            if override.exists():
                return override

        candidates: set[Path] = set()
        try:
            result = subprocess.run(
                ["mdfind", f"kMDItemCFBundleIdentifier == '{BUNDLE_ID}'"],
                capture_output=True,
                text=True,
                check=False,
            )
            if result.returncode == 0:
                for line in result.stdout.splitlines():
                    line = line.strip()
                    if line:
                        candidates.add(Path(line))
        except Exception:
            pass

        for folder in (Path("/Applications"), Path.home() / "Applications"):
            if folder.is_dir():
                for app in folder.glob("Ableton Live*.app"):
                    candidates.add(app)

        best_app = None
        best_version = (-1,)
        for app in candidates:
            info_plist = app / "Contents" / "Info.plist"
            if not info_plist.is_file():
                continue
            try:
                with open(info_plist, "rb") as handle:
                    data = plistlib.load(handle)
                raw_version = str(data.get("CFBundleShortVersionString", "0"))
                parsed = _parse_version(raw_version)
                if parsed > best_version:
                    best_version = parsed
                    best_app = app
            except Exception:
                continue

        return best_app

    def is_running(self) -> bool:
        """Check whether Ableton Live is running."""
        result = subprocess.run(
            ["pgrep", "-x", "Live"],
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
        )
        return result.returncode == 0

    def quit(self, timeout: float = 300.0) -> bool:
        """Ask Ableton Live to quit and wait until it closes."""
        if not self.is_running():
            return True

        print(f"quitting {self.title} - answer its save dialog if it asks")
        subprocess.run(
            [
                "osascript",
                "-e",
                "ignoring application responses",
                "-e",
                f'tell application id "{BUNDLE_ID}" to quit',
                "-e",
                "end ignoring",
            ],
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
        )

        start = time.time()
        while time.time() - start < timeout:
            time.sleep(0.25)
            if not self.is_running():
                return True
        return not self.is_running()

    def open(self, session: Optional[Path]) -> None:
        """Launch Ableton Live optionally opening a session file."""
        app = self.find_app()
        if app is None:
            raise LoaderError("Ableton Live is not installed")
        cmd = ["open", "-a", str(app)]
        if session is not None:
            cmd.append(str(session))
        subprocess.run(cmd, check=True)

    def integration_present(self) -> bool:
        """Check whether the JuceLoader Remote Script file exists on disk."""
        return _script_target().is_file()

    def integration_installed(self) -> bool:
        """Check whether the JuceLoader Remote Script is installed in Live's User Library."""
        source = _script_source()
        target = _script_target()
        if not source.is_file() or not target.is_file():
            return False
        try:
            return source.read_bytes() == target.read_bytes()
        except OSError:
            return False

    def install_integration(self) -> list[str]:
        """Copy the JuceLoader Remote Script into Live's User Library and return instructions."""
        source = _script_source()
        target = _script_target()
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(source.read_bytes())
        return [
            "In Live, Settings > Link, Tempo & MIDI:",
            "  1. Set a free Control Surface slot to JuceLoader (Input and Output: None).",
            "  2. Restart Live.",
        ]

    def request_load(self, plugin_name: str, fmt: str) -> str:
        """Write a load request for the JuceLoader Remote Script and return the request id."""
        folder = _exchange_folder()
        folder.mkdir(parents=True, exist_ok=True)
        reply_file = folder / "reply.json"
        if reply_file.exists():
            try:
                reply_file.unlink()
            except OSError:
                pass

        req_id = uuid.uuid4().hex
        payload = {
            "id": req_id,
            "plugin": plugin_name,
            "format": fmt,
            "created": time.time(),
        }
        temp_file = folder / f"request.{req_id}.tmp"
        temp_file.write_text(json.dumps(payload))
        os.replace(str(temp_file), str(folder / "request.json"))
        return req_id

    def wait_for_reply(self, request_id: str, timeout: float = 180.0) -> Optional[dict]:
        """Wait for the JuceLoader Remote Script to write reply.json and return its contents."""
        folder = _exchange_folder()
        reply_file = folder / "reply.json"
        start = time.time()
        while time.time() - start < timeout:
            if reply_file.is_file():
                try:
                    data = json.loads(reply_file.read_text())
                    if data.get("id") == request_id:
                        try:
                            reply_file.unlink()
                        except OSError:
                            pass
                        return data
                except (json.JSONDecodeError, OSError):
                    pass
            time.sleep(0.5)
        return None
