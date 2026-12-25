"""A test run: the plugin is played in its DAW after a run has opened it, and what it did is judged against a scenario."""

import json
import subprocess
import sys
import time
from dataclasses import dataclass
from pathlib import Path
from typing import Callable, Optional

from juceloader import args, config, daws, history, midi, scenario, testport
from juceloader.daws.base import Daw
from juceloader.errors import LoaderError
from juceloader.plan import Plan

PORT_WAIT = 20.0
STATUS_DELAY = 1.0
RECORD_MARGIN = 1.0


@dataclass
class Recording:
    """What one stretch of playback in the DAW gave: the MIDI recorded, the plugin's status while playing, and how the transport was started."""

    events: list[midi.MidiEvent]
    status: Optional[dict]
    started_by: str


def scenario_for(req: args.Request, cwd: Path, settings: config.TestSettings) -> scenario.Scenario:
    """The scenario a test runs: the file named on the command line or the defaults, with the length of play taken from --seconds, then the file, then the project's settings."""
    case = scenario.load((cwd / req.scenario).resolve()) if req.scenario else scenario.Scenario()
    if req.seconds is not None:
        case.seconds = req.seconds
    elif req.scenario is None and settings.seconds is not None:
        case.seconds = settings.seconds
    return case


def listened_ports(plan_obj: Plan, settings: config.TestSettings) -> tuple[Optional[str], Optional[str]]:
    """The MIDI sources a test records: the plugin's own output port and the probe port, each None when it does not exist."""
    available = midi.sources()
    output = settings.output_port or plan_obj.plugin_name
    if output not in available:
        print(f"note: no MIDI source named {output}, so the plugin's notes are not recorded; run-plugin init --output-port NAME names it")
        output = None
    probe = settings.probe_port
    if probe is not None and probe not in available:
        raise LoaderError(f"the probe port {probe} is not a MIDI source; sources: {', '.join(available)}")
    return output, probe


def play(daw_adapter: Daw, settings: config.TestSettings, case: scenario.Scenario, sources: list[str], port: Optional[testport.PortFile]) -> Recording:
    """Record the given MIDI sources while the DAW plays for the scenario's length, reading the plugin's status one second in."""
    recorder = midi.Recorder(sources, case.seconds + RECORD_MARGIN)
    if sources:
        recorder.start()
    started_by = daw_adapter.start_playback(settings)
    first_look = min(STATUS_DELAY, case.seconds)
    time.sleep(first_look)
    status = testport.status(port.port) if port is not None else None
    time.sleep(case.seconds - first_look)
    daw_adapter.stop_playback(settings)
    events = recorder.finish() if sources else []
    return Recording(events, status, started_by)


def load_state(port: Optional[testport.PortFile], state: Path) -> None:
    """Load the scenario's saved plugin state through the test port before playing."""
    if port is None:
        raise LoaderError(f"the scenario loads {state.name}, but the plugin opened no test port (only debug builds open one)")
    testport.set_state(port.port, state.read_bytes())
    print(f"loaded {state.name} into the plugin")


def save_state(port: Optional[testport.PortFile], target: Path) -> None:
    """Write the plugin's current state, taken through the test port, to a file a scenario can load."""
    if port is None:
        raise LoaderError("--save-state needs the plugin's test port, which only debug builds open")
    target.write_bytes(testport.get_state(port.port))
    print(f"saved the plugin's state to {target}")


def screenshot(daw_adapter: Daw, plan_obj: Plan, folder: Path) -> Optional[Path]:
    """Capture the plugin's editor window in the DAW into the results folder; None when no editor window is open or capture is not allowed."""
    window = daw_adapter.plugin_window(plan_obj.plugin_name)
    if window is None:
        print(f"note: no {plan_obj.plugin_name} window is open in {daw_adapter.title}, so no screenshot was taken")
        return None
    image = folder / "plugin.png"
    result = subprocess.run(["screencapture", "-x", "-o", "-l", str(window), str(image)], capture_output=True, text=True, check=False)
    if result.returncode != 0 or not image.is_file():
        print("note: the screenshot failed; allow your terminal under Privacy & Security, Screen Recording")
        return None
    return image


def outcome(recording: Recording, output: Optional[str], probe: Optional[str], settings: config.TestSettings) -> scenario.Outcome:
    """Turn what was recorded into an outcome, leaving out the transport notes a probe on the remote port also hears."""
    transport_notes = [note for note in (settings.play_note, settings.stop_note) if note is not None]
    echoed = transport_notes if probe is not None and probe == settings.remote_port else []
    played = midi.notes(recording.events, output) if output else []
    routed = midi.notes(recording.events, probe, ignore=echoed) if probe else None
    return scenario.Outcome(notes=played, routed_notes=routed, status=recording.status)


def write_report(folder: Path, seen: scenario.Outcome, found: list[str], image: Optional[Path]) -> Path:
    """Write what the test saw and what failed to report.json in the results folder."""
    report = folder / "report.json"
    contents = {
        "passed": not found,
        "failures": found,
        "notes": seen.notes,
        "routed_notes": seen.routed_notes,
        "status": seen.status,
        "crash_reports": seen.crash_reports,
        "log_errors": seen.log_errors,
        "screenshot": str(image) if image else None,
    }
    report.write_text(json.dumps(contents, indent=2) + "\n", encoding="utf-8")
    return report


def print_result(seen: scenario.Outcome, found: list[str], report: Path) -> int:
    """Print what the plugin played and each failure; exit status 1 when anything failed."""
    print(f"played notes: {seen.notes}")
    if seen.routed_notes is not None:
        print(f"routed notes: {seen.routed_notes}")
    if seen.status is not None:
        print("status: " + ", ".join(f"{key} {value}" for key, value in seen.status.items() if key != "ok"))
    print(f"report: {report}")
    if not found:
        print("test passed")
        return 0
    for line in found:
        sys.stderr.write(f"run-plugin: test failed: {line}\n")
    return 1


def run(req: args.Request, cwd: Path, plan_obj: Plan, open_plugin: Callable[[], int]) -> int:
    """Open the plugin in its DAW with open_plugin, play it, record what it does, and judge that against the scenario."""
    if plan_obj.daw is None:
        raise LoaderError("run-plugin test plays the plugin in a DAW; a standalone app is not tested")
    settings = (config.load(plan_obj.root) or config.ProjectConfig(root=plan_obj.root)).test
    case = scenario_for(req, cwd, settings)
    daw_adapter = daws.get(plan_obj.daw)
    started = time.time()

    loaded = open_plugin()
    if loaded != 0:
        return loaded

    port = testport.wait_for_port(plan_obj.plugin_name, PORT_WAIT)
    if port is None:
        print(f"note: {plan_obj.plugin_name} opened no test port, so its state and status are not checked (only debug builds open one)")
    if case.state is not None:
        load_state(port, case.state)
    output, probe = listened_ports(plan_obj, settings)
    sources = [source for source in (output, probe) if source is not None]
    watch = daw_adapter.watch_load()

    recording = play(daw_adapter, settings, case, sources, port)
    print(recording.started_by)

    folder = history.test_folder(plan_obj.root)
    image = screenshot(daw_adapter, plan_obj, folder) if case.screenshot else None
    if req.save_state:
        save_state(port, (cwd / req.save_state).resolve())

    seen = outcome(recording, output, probe, settings)
    seen.crash_reports = daw_adapter.crash_reports_since(started)
    seen.log_errors = daw_adapter.log_errors_since(watch, plan_obj.plugin_name)
    seen.daw_running = daw_adapter.is_running()
    found = scenario.failures(case, seen)
    return print_result(seen, found, write_report(folder, seen, found, image))
