"""Ableton Live remote script that loads JUCE plugins into Live on request."""

import json
import os
import re
import time
from pathlib import Path

import Live
from _Framework.ControlSurface import ControlSurface


def _format_of(uri: str, folder_names: list[str]) -> str:
    """Determine plugin format from URI and ancestor folder names."""
    candidates = set()
    for s in [uri] + list(folder_names):
        lower_s = s.lower()
        for token in re.findall(r"[a-z0-9]+", lower_s):
            candidates.add(token)
        whole = lower_s.replace("%20", "").replace(" ", "")
        if whole:
            candidates.add(whole)

    if "vst3" in candidates:
        return "vst3"
    if any(item in candidates for item in ("au", "auv2", "auv3", "audiounit", "audiounits")):
        return "au"
    if any(item in candidates for item in ("vst", "vst2")):
        return "vst"
    return "unknown"


class JuceLoader(ControlSurface):
    """MIDI remote script that listens for plugin load requests."""

    def __init__(self, c_instance):
        """Initialise the remote script instance with Live control surface context."""
        super().__init__(c_instance)
        self._exchange_folder = Path(os.path.expanduser("~/Library/Application Support/JuceLoader/ableton"))
        self._last_poll = 0.0
        self._candidate_id = None
        self._consecutive_seen = 0

    def update_display(self):
        """Poll periodically for load requests and handle them once ready."""
        try:
            super().update_display()
            now = time.time()
            if now - self._last_poll < 1.0:
                return
            self._last_poll = now
            self._check_for_requests()
        except Exception as exc:
            self.log_message(f"JuceLoader update_display error: {exc}")

    def _check_for_requests(self):
        """Check the exchange folder for pending request.json."""
        req_file = self._exchange_folder / "request.json"
        if not req_file.is_file():
            self._candidate_id = None
            self._consecutive_seen = 0
            return

        try:
            raw_text = req_file.read_text(encoding="utf-8")
            data = json.loads(raw_text)
        except Exception:
            return

        req_id = data.get("id")
        created = data.get("created", 0.0)

        if time.time() - created > 600.0:
            try:
                req_file.unlink()
            except OSError:
                pass
            self._candidate_id = None
            self._consecutive_seen = 0
            return

        if req_id == self._candidate_id:
            self._consecutive_seen += 1
        else:
            self._candidate_id = req_id
            self._consecutive_seen = 1

        if self._consecutive_seen >= 3:
            try:
                req_file.unlink()
            except OSError:
                pass
            self._candidate_id = None
            self._consecutive_seen = 0
            self._handle_request(data)

    def _handle_request(self, data):
        """Find the matching plugin in Live's browser and load it onto a new track."""
        req_id = data.get("id")
        plugin_name = data.get("plugin", "")
        requested_fmt = data.get("format", "")
        reply = {
            "id": req_id,
            "status": "error",
            "format_known": True,
            "track": None,
            "uri": None,
            "candidates": [],
            "message": "",
        }

        try:
            candidates = self._find_candidates(plugin_name)
            reply["candidates"] = [
                {"path": c["path"], "uri": c["uri"], "format": c["format"]}
                for c in candidates
            ]

            chosen = None
            for cand in candidates:
                if cand["format"] == requested_fmt:
                    chosen = cand
                    break

            if chosen is None:
                unknowns = [c for c in candidates if c["format"] == "unknown"]
                if len(unknowns) == 1:
                    chosen = unknowns[0]
                    reply["format_known"] = False

            if chosen is None:
                reply["status"] = "not-found"
                reply["message"] = f"plugin '{plugin_name}' ({requested_fmt}) not found"
            else:
                song = self.song()
                song.create_midi_track(len(song.tracks))
                track = song.tracks[-1]
                song.view.selected_track = track
                browser = Live.Application.get_application().browser
                browser.load_item(chosen["item"])
                reply["status"] = "loaded"
                reply["track"] = track.name
                reply["uri"] = chosen["uri"]
                reply["message"] = f"loaded {plugin_name} onto {track.name}"
        except Exception as exc:
            reply["status"] = "error"
            reply["message"] = str(exc)

        try:
            self._write_reply(reply)
        except Exception as exc:
            self.log_message(f"JuceLoader write reply error: {exc}")

        self.log_message(f"JuceLoader: request {req_id} -> {reply['status']} ({reply['message']})")

    def _find_candidates(self, plugin_name):
        """Recursively search Live browser plugins for items matching the plugin name."""
        app = Live.Application.get_application()
        root_plugins = app.browser.plugins
        found = []

        def search_folder(folder, parents, depth):
            if depth > 6:
                return
            for child in getattr(folder, "children", []):
                folder_names = parents + [getattr(folder, "name", "")]
                is_loadable = getattr(child, "is_loadable", False)
                child_name = getattr(child, "name", "")
                if is_loadable and child_name.lower() == plugin_name.lower():
                    uri = getattr(child, "uri", "")
                    fmt = _format_of(uri, folder_names)
                    path_parts = folder_names[1:] + [child_name] if len(folder_names) > 1 else [child_name]
                    path_str = "/".join(path_parts)
                    found.append({"item": child, "path": path_str, "uri": uri, "format": fmt})
                if hasattr(child, "children"):
                    search_folder(child, folder_names, depth + 1)

        search_folder(root_plugins, [], 0)
        return found

    def _write_reply(self, reply):
        """Write reply.json atomically into the exchange folder."""
        self._exchange_folder.mkdir(parents=True, exist_ok=True)
        temp_file = self._exchange_folder / f"reply.{reply['id']}.tmp"
        temp_file.write_text(json.dumps(reply), encoding="utf-8")
        os.replace(str(temp_file), str(self._exchange_folder / "reply.json"))


def create_instance(c_instance):
    """Instantiate and return the JuceLoader control surface instance."""
    return JuceLoader(c_instance)
