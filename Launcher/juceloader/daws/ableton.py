"""Ableton Live DAW adapter and session format inspection."""

import gzip
import os
import re
import subprocess
import tempfile
import time
import xml.etree.ElementTree as ET
from pathlib import Path
from typing import Optional
from xml.sax.saxutils import escape

from juceloader import midi
from juceloader.config import TestSettings
from juceloader.daws.base import LoadVerdict, SessionHolding
from juceloader.daws.macapp import MacDaw
from juceloader.errors import LoaderError
from juceloader.project import PluginCodes

PREFERENCES_ENV = "JUCELOADER_ABLETON_PREFERENCES"
LOG_GLOB = "Live */Log.txt"
LOADED_LINE = re.compile(r"VST3: plugin processor successfully loaded: .*?'(?P<name>[^']*)'.*?\(cid: \{(?P<cid>[0-9A-Fa-f-]+)\}\)")
DEVICE_TEMPLATE = Path(__file__).with_name("ableton_vst3_device.xml")
JUCE_CLASS_ID_WORDS = (0xABCDEF01, 0x9182FAEB)

DEVICE_BLOCK = re.compile(r"<PluginDevice\b.*?</PluginDevice>", re.S)
VST3_INFO_BLOCK = re.compile(r"<Vst3PluginInfo\b.*?</Vst3PluginInfo>", re.S)
VST3_INFO_NAME = re.compile(r'</Preset>\s*<Name Value="([^"]*)"')
UID_CODE_FIELD = re.compile(r'(<Fields\.([23]) Value=")-?\d+(")')
BRANCH_DEVICE_ID = re.compile(r"(device:vst3:[a-z-]+:)[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}")
NEXT_POINTEE_ID = re.compile(r'<NextPointeeId Value="(\d+)"')
FIRST_DEVICE_CHAIN = re.compile(r"<DeviceChain>\s*<Devices\s*(/>|>)")
PRESS_SPACE_SCRIPT = 'tell application id "com.ableton.live" to activate\ndelay 0.5\ntell application "System Events" to key code 49'


def _saved_codes(info: ET.Element) -> Optional[PluginCodes]:
    """Read the manufacturer and plugin codes from the class id a VST3 device was saved with."""
    uid = info.find("Uid")
    if uid is None:
        return None
    words = []
    for name in ("Fields.2", "Fields.3"):
        field = uid.find(name)
        if field is None:
            return None
        try:
            words.append(int(field.attrib.get("Value", "")) & 0xFFFFFFFF)
        except ValueError:
            return None
    return PluginCodes(manufacturer=words[0], plugin=words[1])


def plugin_formats_in_session(path: Path, plugin_name: str, codes: Optional[PluginCodes]) -> SessionHolding:
    """Inspect a Live set file and return what it holds of the named plugin, telling VST3 devices saved under another identity apart."""
    try:
        source = gzip.open(path, "rb")
    except Exception as err:
        raise LoaderError(f"cannot open Live set {path}: {err}")

    holding = SessionHolding(expected=codes)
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
                                    saved = None
                                    if fmt == "vst3":
                                        saved = _saved_codes(child)
                                    if codes is None or saved is None or saved == codes:
                                        holding.loadable.add(fmt)
                                    else:
                                        holding.stale[fmt] = saved
                elem.clear()
    except Exception as err:
        raise LoaderError(f"cannot parse Live set {path}: {err}")
    finally:
        source.close()

    return holding


def _class_id_words(codes: PluginCodes) -> tuple[int, int, int, int]:
    """The four words of the VST3 class id JUCE builds from a plugin's manufacturer and plugin codes."""
    return (*JUCE_CLASS_ID_WORDS, codes.manufacturer, codes.plugin)


def _signed(word: int) -> int:
    """A 32-bit word the way Live writes it, as a signed integer."""
    return word - 2 ** 32 if word >= 2 ** 31 else word


def _guid(words: tuple[int, int, int, int]) -> str:
    """The class id as the dashed hexadecimal string Live keeps in a device's browser id."""
    digits = "".join(f"{word:08x}" for word in words)
    return f"{digits[:8]}-{digits[8:12]}-{digits[12:16]}-{digits[16:20]}-{digits[20:]}"


def _read_set(path: Path) -> str:
    """The text of a Live set file."""
    try:
        with gzip.open(path, "rb") as handle:
            return handle.read().decode("utf-8")
    except Exception as err:
        raise LoaderError(f"cannot read Live set {path}: {err}")


def _write_set(path: Path, text: str) -> None:
    """Replace a Live set file with new text, all at once so an interrupted write cannot leave half a set."""
    handle, temporary = tempfile.mkstemp(dir=path.parent, suffix=".als.tmp")
    os.close(handle)
    try:
        with gzip.open(temporary, "wb") as out:
            out.write(text.encode("utf-8"))
        os.replace(temporary, path)
    except Exception as err:
        Path(temporary).unlink(missing_ok=True)
        raise LoaderError(f"cannot write Live set {path}: {err}")


def retarget_vst3(text: str, plugin_name: str, codes: PluginCodes) -> tuple[str, int]:
    """Give every VST3 device in a set's text that is named plugin_name the class id of codes; returns the new text and how many devices changed."""
    words = _class_id_words(codes)
    guid = _guid(words)
    changed = 0

    def fix_device(match: re.Match) -> str:
        nonlocal changed
        block = match.group(0)
        info = VST3_INFO_BLOCK.search(block)
        if info is None:
            return block
        named = VST3_INFO_NAME.search(info.group(0))
        if named is None or named.group(1).lower() != plugin_name.lower():
            return block
        info_text = UID_CODE_FIELD.sub(lambda f: f.group(1) + str(_signed(words[int(f.group(2))])) + f.group(3), info.group(0))
        fixed = block[: info.start()] + info_text + block[info.end():]
        fixed = BRANCH_DEVICE_ID.sub(lambda b: b.group(1) + guid, fixed)
        if fixed != block:
            changed += 1
        return fixed

    return DEVICE_BLOCK.sub(fix_device, text), changed


def add_vst3(text: str, plugin_name: str, codes: PluginCodes) -> str:
    """Put a new instance of the plugin at the start of the first MIDI track's devices, with fresh ids."""
    track = re.search(r"<MidiTrack\b", text)
    chain = FIRST_DEVICE_CHAIN.search(text, track.end()) if track else None
    if chain is None:
        raise LoaderError(f"the dev set has no MIDI track to put {plugin_name} on; add the plugin to a track yourself and save the set")
    pointee = NEXT_POINTEE_ID.search(text)
    if pointee is None:
        raise LoaderError("this Live set has no NextPointeeId, so a device cannot be added to it safely")

    words = _class_id_words(codes)
    template = DEVICE_TEMPLATE.read_text(encoding="utf-8").rstrip("\n")
    first_pointee = int(pointee.group(1))
    slots = sorted({int(n) for n in re.findall(r"@P(\d+)@", template)})
    device = template
    for slot in slots:
        device = device.replace(f"@P{slot}@", str(first_pointee + slot))
    for index, word in enumerate(words):
        device = device.replace(f"@F{index}@", str(_signed(word)))
    device = device.replace("@GUID@", _guid(words)).replace("@NAME@", escape(plugin_name, {'"': "&quot;"}))

    devices_at = text.index("<Devices", chain.start())
    line_start = text.rfind("\n", 0, devices_at) + 1
    indent = text[line_start:devices_at] if not text[line_start:devices_at].strip() else ""
    child_indent = indent + "\t"
    existing = []
    if chain.group(1) == ">":
        end = re.compile(r"\n" + re.escape(indent) + r"</Devices>").search(text, chain.end())
        if end is not None:
            existing = [int(n) for n in re.findall(r"^" + re.escape(child_indent) + r'<\w+ Id="(\d+)"', text[chain.end(): end.start()], re.M)]
    device = device.replace("@DEVICE_ID@", str(max(existing) + 1 if existing else 0))
    block = "\n".join((child_indent + line) if line else line for line in device.split("\n"))

    if chain.group(1) == "/>":
        text = text[:devices_at] + f"<Devices>\n{block}\n{indent}</Devices>" + text[chain.end():]
    else:
        text = text[: chain.end()] + "\n" + block + text[chain.end():]
    return text[: pointee.start()] + f'<NextPointeeId Value="{first_pointee + len(slots)}"' + text[pointee.end():]


def _preferences_dir() -> Path:
    """The folder holding one Live Log.txt per installed version."""
    override = os.environ.get(PREFERENCES_ENV)
    return Path(override) if override else Path.home() / "Library" / "Preferences" / "Ableton"


def live_log_sizes() -> dict[Path, int]:
    """The size of every Live log, so a later read can take only what Live wrote since."""
    return {path: path.stat().st_size for path in _preferences_dir().glob(LOG_GLOB)}


def live_log_since(sizes: dict[Path, int]) -> str:
    """The text Live has appended to its logs since the sizes in `sizes` were taken."""
    text = ""
    for path in _preferences_dir().glob(LOG_GLOB):
        with open(path, "rb") as handle:
            handle.seek(sizes.get(path, 0))
            text += handle.read().decode("utf-8", "replace")
    return text


def load_verdict(text: str, plugin_name: str, codes: Optional[PluginCodes]) -> Optional[LoadVerdict]:
    """Read lines Live wrote after launch: whether it restored the plugin, and with the class id of `codes`; None while it has said neither."""
    failed = re.search(r"error: VST3: Restore \d+ failed: " + re.escape(plugin_name), text)
    if failed:
        return LoadVerdict(False, f"Live could not restore {plugin_name} ({failed.group(0)})")
    wanted = _guid(_class_id_words(codes)) if codes is not None else None
    loaded = [m.group("cid") for m in LOADED_LINE.finditer(text) if m.group("name") == plugin_name]
    if any(wanted is None or cid.lower() == wanted for cid in loaded):
        if f"VST3: Restored: {plugin_name}" in text or f"VST3: Created: {plugin_name}" in text:
            return LoadVerdict(True, f"Live loaded {plugin_name}" + (f" ({codes.text()})" if codes is not None else ""))
        return None
    if loaded:
        return LoadVerdict(False, f"Live loaded {plugin_name} with class id {loaded[-1].upper()}, not the build's {wanted.upper()}")
    return None


def log_errors(text: str, plugin_name: str) -> list[str]:
    """The lines of Live's log text that report an error and name the plugin."""
    return [line.strip() for line in text.splitlines() if "error" in line.lower() and plugin_name in line]


def remote_port(settings: TestSettings) -> str:
    """The MIDI destination Live's mapped transport notes are sent to; a play or stop note needs one."""
    if not settings.remote_port:
        raise LoaderError("a play or stop note is set but no remote port; run-plugin init --remote-port NAME names the MIDI port Live takes remote control from")
    return settings.remote_port


def press_space() -> None:
    """Bring Live to the front and press the space bar, which starts and stops its transport."""
    result = subprocess.run(["osascript", "-e", PRESS_SPACE_SCRIPT], capture_output=True, text=True, timeout=20, check=False)
    if result.returncode != 0:
        raise LoaderError(f"could not press the space bar in Live (allow your terminal under Privacy & Security, Accessibility): {result.stderr.strip()}")


class Ableton(MacDaw):
    """DAW adapter for Ableton Live."""

    name = "ableton"
    aliases = ("ableton", "live", "abletonlive")
    title = "Ableton Live"
    session_extensions = (".als",)
    formats = ("vst3", "au")
    editable_formats = ("vst3",)
    checked_formats = ("vst3",)
    bundle_id = "com.ableton.live"
    process_name = "Live"
    app_glob = "Ableton Live*.app"
    app_env = "JUCELOADER_ABLETON_APP"
    plugin_window_suffix = "/"

    def start_playback(self, settings: TestSettings) -> str:
        """Start Live's transport: the mapped play note when one is set, else the space bar."""
        if settings.play_note is None:
            press_space()
            return "pressed the space bar in Live to start playback"
        port = remote_port(settings)
        midi.send(port, midi.note_on(settings.play_note))
        midi.send(port, midi.note_off(settings.play_note))
        return f"sent the play note {settings.play_note} to {port}"

    def stop_playback(self, settings: TestSettings) -> None:
        """Stop Live's transport: the mapped stop note when one is set, else the space bar."""
        if settings.stop_note is None:
            press_space()
            return
        port = remote_port(settings)
        midi.send(port, midi.note_on(settings.stop_note))
        midi.send(port, midi.note_off(settings.stop_note))

    def log_errors_since(self, watch: dict[Path, int], plugin_name: str) -> list[str]:
        """The lines Live logged since watch_load that report an error and name the plugin."""
        return log_errors(live_log_since(watch), plugin_name)

    def watch_load(self) -> dict[Path, int]:
        """Note where Live's logs end, before Live is opened."""
        return live_log_sizes()

    def confirm_load(self, watch: dict[Path, int], plugin_name: str, codes: Optional[PluginCodes], timeout: float, poll: float = 0.5) -> Optional[LoadVerdict]:
        """Read Live's log until it says the plugin was restored or could not be, or until timeout seconds have passed."""
        deadline = time.time() + timeout
        while True:
            verdict = load_verdict(live_log_since(watch), plugin_name, codes)
            if verdict is not None or time.time() >= deadline:
                return verdict
            time.sleep(poll)

    def install_plugin(self, session: Path, plugin_name: str, codes: Optional[PluginCodes], fmt: str) -> str:
        """Make the set hold a loadable VST3 instance of the plugin: rewrite the identity of the ones it has, or add one."""
        if fmt not in self.editable_formats:
            raise LoaderError(f"{self.title} sets can only be edited for {', '.join(self.editable_formats)}, not {fmt}")
        if codes is None:
            raise LoaderError("the build folder records no manufacturer and plugin codes, so the plugin cannot be added to the set")
        text = _read_set(session)
        fixed, changed = retarget_vst3(text, plugin_name, codes)
        if changed:
            _write_set(session, fixed)
            return f"updated {changed} {plugin_name} device{'s' if changed != 1 else ''} to {codes.text()}"
        _write_set(session, add_vst3(text, plugin_name, codes))
        return f"added {plugin_name} ({fmt}) to the first MIDI track"

    def plugin_formats_in_session(self, session: Path, plugin_name: str, codes: Optional[PluginCodes]) -> SessionHolding:
        """Return what the session holds of the named plugin."""
        return plugin_formats_in_session(session, plugin_name, codes)
