"""Command-line interface entry point and command dispatch."""

import base64
import json
import subprocess
import sys
import time
from dataclasses import dataclass
from enum import Enum
from pathlib import Path
from typing import Optional

from juceloader import appctl, args, build, config, daws, help, history, midi, plan, project, scenario, testport
from juceloader.daws.base import Daw, SessionHolding
from juceloader.errors import LoaderError, UsageError
from juceloader.plan import Plan

LOAD_WAIT = 60.0
PORT_WAIT = 20.0
STATUS_DELAY = 1.0
RECORD_MARGIN = 1.0


def _session_holding(plan_obj: Plan, daw_adapter: Daw) -> Optional[SessionHolding]:
    """Read what the dev set holds of the plugin against the codes the build is configured with; None when there is no dev set."""
    if plan_obj.session is None:
        return None
    codes = project.read_codes(plan_obj.build_dir, plan_obj.plugin_target)
    return daw_adapter.plugin_formats_in_session(plan_obj.session, plan_obj.plugin_name, codes)


class SessionAction(Enum):
    """What a run does with the dev set: reopen it as it is, rewrite the identity of its plugin, add the plugin to it, or leave that to the user."""

    REOPEN = "reopen"
    UPDATE = "update"
    ADD = "add"
    BY_HAND = "by hand"


def _session_action(plan_obj: Plan, holding: Optional[SessionHolding], daw_adapter: Daw) -> SessionAction:
    """Decide what the run does with the dev set so the plugin in it loads the build."""
    if holding is None:
        return SessionAction.BY_HAND
    if plan_obj.format in holding.stale:
        return SessionAction.UPDATE if plan_obj.format in daw_adapter.editable_formats else SessionAction.BY_HAND
    if plan_obj.format in holding.loadable:
        return SessionAction.REOPEN
    return SessionAction.ADD if plan_obj.format in daw_adapter.editable_formats else SessionAction.BY_HAND


def _stale_description(plan_obj: Plan, holding: SessionHolding) -> str:
    """Say which saved identity the dev set's plugin has and which the build has."""
    saved = holding.stale[plan_obj.format].text()
    return f"the dev set's {plan_obj.plugin_name} ({plan_obj.format}) was saved as {saved} but the build is {holding.expected.text()}"


def print_plan(p: Plan) -> None:
    """Print the resolved plan decisions and their reasons to stdout."""
    print(f"project:      {p.root.name} ({p.reasons.get('project', '')})")
    print(f"plugin:       {p.plugin_target} -> {p.plugin_name} ({p.reasons.get('plugin', '')})")
    print(f"format:       {p.format} -> target {p.target} ({p.reasons.get('format', '')})")
    print(f"build folder: {p.build_dir} ({p.reasons.get('build_dir', '')})")
    if p.daw:
        print(f"daw:          {p.daw} ({p.reasons.get('daw', '')})")
    else:
        print("daw:          none (standalone)")
    if p.session:
        print(f"dev set:      {p.session}")
    elif p.daw:
        print("dev set:      new empty session")

    if p.daw and p.session:
        daw_adapter = daws.get(p.daw)
        holding = _session_holding(p, daw_adapter)
        action = _session_action(p, holding, daw_adapter)
        if action == SessionAction.REOPEN:
            print("action:        reopening the dev set; it holds the plugin")
        elif action == SessionAction.UPDATE:
            print(f"action:        will rewrite the dev set's plugin identity ({_stale_description(p, holding)}), keeping a copy of the set")
        elif action == SessionAction.ADD:
            print(f"action:        will add {p.plugin_name} ({p.format}) to the dev set, keeping a copy of the set")
        else:
            print(f"action:        {daw_adapter.title} sets cannot be edited for {p.format}; add the plugin by hand")
    elif p.daw:
        print("action:        no dev set, so the plugin cannot be placed for you; run-plugin set FILE")


def print_tool_plan(p: plan.ToolPlan) -> None:
    """Print the application a tool run builds and opens, the arguments it gets and why."""
    print(f"app:          {p.target} ({p.reasons.get('app', '')})")
    print(f"app args:     {' '.join(p.args) if p.args else 'none'} ({p.reasons.get('args', '')})")
    print(f"build folder: {p.build_dir} ({p.reasons.get('build_dir', '')})")


def _run_tool(req: args.Request, cwd: Path) -> int:
    """Check for a running copy before building and opening the application."""
    plan_obj = plan.resolve_tool(req, cwd)
    print_tool_plan(plan_obj)

    if plan_obj.app_path is not None:
        if plan_obj.keep_open:
            if appctl.path_running(str(plan_obj.app_path)):
                raise LoaderError(f"{plan_obj.target} is already running. Left it open. No build or launch was attempted.")
        elif not _quit_standalone(plan_obj.app_path, plan_obj.target):
            raise LoaderError(f"{plan_obj.target} is still open, so nothing was built")

    if req.build:
        build.build(plan_obj.build_dir, plan_obj.target)

    built = next((app.path for app in project.find_apps(plan_obj.build_dir) if app.target == plan_obj.target), None)
    if built is None:
        raise LoaderError(f"no application bundle for target {plan_obj.target} in {plan_obj.build_dir}")

    command = ["open", str(built)]
    if plan_obj.args:
        command += ["--args", *plan_obj.args]
    subprocess.run(command, check=True)
    return 0


def _built_artefact(plan_obj: Plan, fmt: str) -> Optional[Path]:
    """Find the built artefact path for the planned plugin and format."""
    plugins = project.find_plugins(plan_obj.build_dir)
    for p in plugins:
        if p.target == plan_obj.plugin_target:
            return p.built.get(fmt)
    return None


def _run_help(req: args.Request) -> int:
    """Display help documentation for the given topic or overview."""
    txt = help.text(req.topic)
    if txt is None:
        topics_str = ", ".join(help.TOPICS)
        sys.stderr.write(f"run-plugin: unknown help topic '{req.topic}'; available topics: {topics_str}\n")
        return 2
    print(txt)
    return 0


def _run_show(req: args.Request, cwd: Path) -> int:
    """Resolve and print the plan without modifying anything."""
    plan_obj = plan.resolve(req, cwd)
    print_plan(plan_obj)
    return 0


def _quit_standalone(app_path: Path, title: str) -> bool:
    """Close a built standalone app if it is running; False if it is still open after ten seconds."""
    if not appctl.path_running(str(app_path)):
        print(f"{title} is not running")
        return True
    appctl.request_quit(f'application "{app_path}"')
    closed = appctl.wait_for_quit(lambda: appctl.path_running(str(app_path)), None, 10.0)
    if closed:
        print(f"{title} closed")
    return closed


def _run_quit(req: args.Request, cwd: Path) -> int:
    """Close the project's standalone app, the named DAW, or every installed DAW that is running."""
    if req.format == "standalone":
        plan_obj = plan.resolve(req, cwd)
        app_path = _built_artefact(plan_obj, "standalone")
        if app_path is None:
            raise LoaderError(f"standalone artefact not found for {plan_obj.plugin_target} in {plan_obj.build_dir}")
        if _quit_standalone(app_path, f"{plan_obj.plugin_name} standalone"):
            return 0
        sys.stderr.write(f"run-plugin: {plan_obj.plugin_name} standalone is still open\n")
        return 1
    status = 0
    for name in [req.daw] if req.daw else daws.installed():
        adapter = daws.get(name)
        if not adapter.is_running():
            print(f"{adapter.title} is not running")
        elif adapter.quit(300.0):
            print(f"{adapter.title} closed")
        else:
            sys.stderr.write(f"run-plugin: {adapter.title} is still open\n")
            status = 1
    return status


def _run_init(req: args.Request, cwd: Path) -> int:
    """Initialise project configuration and display the plan."""
    root = project.find_root(cwd)
    if root is None:
        raise LoaderError(f"not inside a git repository: {cwd}. Run 'run-plugin init' inside a project.")

    cfg = config.load(root) or config.ProjectConfig(root=root)

    if req.set_path is not None:
        set_file = Path(req.set_path)
        resolved_set = (cwd / set_file).resolve() if not set_file.is_absolute() else set_file.resolve()
        if not resolved_set.exists():
            raise LoaderError(f"dev set does not exist: {resolved_set}")
        cfg.dev_set = resolved_set

    if req.daw is not None:
        cfg.daw = req.daw

    if req.format is not None:
        cfg.format = req.format

    if req.build_dir is not None:
        bdir_path = Path(req.build_dir)
        cfg.build_dir = (root / bdir_path).resolve() if not bdir_path.is_absolute() else bdir_path.resolve()

    for name in ("play_note", "stop_note", "remote_port", "probe_port", "output_port"):
        if getattr(req, name) is not None:
            setattr(cfg.test, name, getattr(req, name))

    if req.app_target is not None:
        cfg.app_target = req.app_target

    if req.app_args is not None:
        cfg.app_args = req.app_args

    if req.app_project is not None:
        host = config.find_by_name(req.app_project)
        if host is None:
            raise LoaderError(f"unknown project '{req.app_project}'; run 'run-plugin init' inside it first.")
        cfg.app_project = host.root.name

    found_plugins = []
    b_dir = project.find_build_dir(root, override=cfg.build_dir)
    if b_dir:
        found_plugins = project.find_plugins(b_dir)
        found_apps = project.find_apps(b_dir)
        if len(found_plugins) == 1 and not cfg.plugin_target:
            cfg.plugin_target = found_plugins[0].target
            cfg.plugin_name = found_plugins[0].product
        if len(found_apps) == 1 and not cfg.app_target and not cfg.app_project:
            cfg.app_target = found_apps[0].target

    config.save(cfg)

    if found_plugins:
        print_plan(plan.resolve(req, cwd))
    if not found_plugins or cfg.app_target or cfg.app_project:
        try:
            print_tool_plan(plan.resolve_tool(req, cwd))
        except LoaderError as err:
            if found_plugins:
                raise
            print(f"recorded {root.name}; nothing to run yet: {err}")

    return 0


def _project_config(req: args.Request, cwd: Path) -> config.ProjectConfig:
    """Find the settings of the project the request names, or of the one around the current folder."""
    if req.project:
        cfg = config.find_by_name(req.project)
        if cfg is None:
            raise LoaderError(f"unknown project '{req.project}'. Run 'run-plugin init' inside the project first.")
        return cfg
    root = project.find_root(cwd)
    if root is None:
        raise LoaderError(f"not inside a git repository: {cwd}. Run inside a project or name one.")
    return config.load(root) or config.ProjectConfig(root=root)


def _run_set(req: args.Request, cwd: Path) -> int:
    """Configure or clear the dev set session for a project."""
    cfg = _project_config(req, cwd)
    root = cfg.root

    if req.set_path == "":
        cfg.dev_set = None
        config.save(cfg)
        print(f"cleared dev set for {root.name}")
        return 0

    session_file = Path(req.set_path)
    resolved_session = (cwd / session_file).resolve() if not session_file.is_absolute() else session_file.resolve()
    if not resolved_session.exists():
        raise LoaderError(f"session file does not exist: {resolved_session}")

    daw_name = daws.for_session(resolved_session)
    if daw_name is None:
        raise LoaderError(f"unsupported session file type: {resolved_session.name}")

    cfg.dev_set = resolved_session
    config.save(cfg)
    print(f"set dev set for {root.name} to {resolved_session} ({daw_name})")
    return 0


def _run_run(req: args.Request, cwd: Path) -> int:
    """Execute the full build and launch sequence for the target plugin or app."""
    if plan.runs_as_tool(req, cwd):
        return _run_tool(req, cwd)
    plan_obj = plan.resolve(req, cwd)
    summary_target = f"{plan_obj.plugin_name} ({plan_obj.format}) -> target {plan_obj.target}"
    if plan_obj.session:
        summary_dest = f"opening in {plan_obj.daw} on {plan_obj.session}"
    elif plan_obj.daw:
        summary_dest = f"opening in {plan_obj.daw} (new empty session)"
    else:
        summary_dest = "opening standalone app"
    print(summary_target)
    print(summary_dest)

    if plan_obj.format == "standalone":
        if req.build:
            build.build(plan_obj.build_dir, plan_obj.target)
        app_path = _built_artefact(plan_obj, "standalone")
        if app_path is None:
            raise LoaderError(f"standalone artefact not found for {plan_obj.plugin_target} in {plan_obj.build_dir}")
        if not _quit_standalone(app_path, f"{plan_obj.plugin_name} standalone"):
            raise LoaderError(f"{plan_obj.plugin_name} standalone is still open, so the new build was not opened")
        subprocess.run(["open", str(app_path)], check=True)
        return 0

    daw_adapter = daws.get(plan_obj.daw)
    if plan_obj.format not in daw_adapter.formats:
        raise LoaderError(f"DAW {daw_adapter.title} does not support format {plan_obj.format}")
    if daw_adapter.find_app() is None:
        raise LoaderError(f"{daw_adapter.title} is not installed")

    if not daw_adapter.quit(300.0):
        raise LoaderError(f"{daw_adapter.title} is still open (quit cancelled?); nothing was built")

    if req.build:
        build.build(plan_obj.build_dir, plan_obj.target)

    artefact = _built_artefact(plan_obj, plan_obj.format)
    if artefact is not None:
        warning = build.install_warning(plan_obj.format, artefact)
        if warning:
            print(f"warning: {warning}")

    if plan_obj.format == "au":
        build.refresh_audio_units()

    holding = _session_holding(plan_obj, daw_adapter)
    action = _session_action(plan_obj, holding, daw_adapter)
    _apply_session_action(plan_obj, holding, action, daw_adapter)

    checked = action != SessionAction.BY_HAND and plan_obj.format in daw_adapter.checked_formats
    watch = daw_adapter.watch_load() if checked else None
    daw_adapter.open(plan_obj.session)

    history.record(plan_obj.root, plan_obj.daw, plan_obj.format)
    if watch is None:
        return 0
    return _confirm_load(plan_obj, holding.expected, watch, daw_adapter)


def _apply_session_action(plan_obj: Plan, holding: Optional[SessionHolding], action: SessionAction, daw_adapter: Daw) -> None:
    """Carry out the chosen action on the dev set, keeping a copy of it first, and say what was done."""
    plugin_label = f"{plan_obj.plugin_name} ({plan_obj.format})"
    if action in (SessionAction.UPDATE, SessionAction.ADD):
        if action == SessionAction.UPDATE:
            print(_stale_description(plan_obj, holding))
        copy_path = history.backup_session(plan_obj.root, plan_obj.session)
        result = daw_adapter.install_plugin(plan_obj.session, plan_obj.plugin_name, holding.expected, plan_obj.format)
        print(f"{result} in the dev set (copy of the old set: {copy_path})")
    elif action == SessionAction.REOPEN:
        print(f"dev set holds {plugin_label}; reopening it")
    elif plan_obj.session is None:
        print(f"no dev set, so opening a new empty session without {plugin_label}; run-plugin set FILE names a set to keep it in")
    else:
        print(f"{daw_adapter.title} sets cannot be edited for {plan_obj.format}; add {plugin_label} to the dev set by hand and save it")


def _confirm_load(plan_obj: Plan, codes: Optional[project.PluginCodes], watch: object, daw_adapter: Daw) -> int:
    """Wait for the DAW to report loading the plugin from the dev set; exit status 1 when it reports it could not."""
    print(f"waiting for {daw_adapter.title} to load {plan_obj.plugin_name} (Ctrl-C stops waiting)")
    try:
        verdict = daw_adapter.confirm_load(watch, plan_obj.plugin_name, codes, LOAD_WAIT)
    except KeyboardInterrupt:
        print(f"stopped waiting; {daw_adapter.title} is still loading")
        return 0
    if verdict is None:
        print(f"{daw_adapter.title} did not say whether it loaded {plan_obj.plugin_name} within {LOAD_WAIT:.0f} s; check its window for a dialog")
        return 0
    if verdict.loaded:
        print(verdict.text)
        return 0
    sys.stderr.write(f"run-plugin: {verdict.text}\n")
    return 1


@dataclass
class Recording:
    """What one stretch of playback in the DAW gave: the MIDI recorded, the plugin's status while playing, and how the transport was started."""

    events: list[midi.MidiEvent]
    status: Optional[dict]
    started_by: str


def _test_scenario(req: args.Request, cwd: Path, settings: config.TestSettings) -> scenario.Scenario:
    """The scenario a test runs: the file named on the command line or the defaults, with the length of play taken from --seconds, then the file, then the project's settings."""
    case = scenario.load((cwd / req.scenario).resolve()) if req.scenario else scenario.Scenario()
    if req.seconds is not None:
        case.seconds = req.seconds
    elif req.scenario is None and settings.seconds is not None:
        case.seconds = settings.seconds
    return case


def _listened_ports(plan_obj: Plan, settings: config.TestSettings) -> tuple[Optional[str], Optional[str]]:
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


def _status(port: Optional[testport.PortFile]) -> Optional[dict]:
    """The plugin's status from its test port, or None when it has none."""
    if port is None:
        return None
    return testport.request(port.port, {"command": "status"})


def _play(daw_adapter: Daw, settings: config.TestSettings, case: scenario.Scenario, sources: list[str], port: Optional[testport.PortFile]) -> Recording:
    """Record the given MIDI sources while the DAW plays for the scenario's length, reading the plugin's status one second in."""
    recorder = midi.Recorder(sources, case.seconds + RECORD_MARGIN)
    if sources:
        recorder.start()
    started_by = daw_adapter.start_playback(settings)
    first_look = min(STATUS_DELAY, case.seconds)
    time.sleep(first_look)
    status = _status(port)
    time.sleep(case.seconds - first_look)
    daw_adapter.stop_playback(settings)
    events = recorder.finish() if sources else []
    return Recording(events, status, started_by)


def _load_test_state(port: Optional[testport.PortFile], state: Path) -> None:
    """Load the scenario's saved plugin state through the test port before playing."""
    if port is None:
        raise LoaderError(f"the scenario loads {state.name}, but the plugin opened no test port (only debug builds open one)")
    encoded = base64.b64encode(state.read_bytes()).decode("ascii")
    testport.request(port.port, {"command": "setState", "state": encoded})
    print(f"loaded {state.name} into the plugin")


def _save_test_state(port: Optional[testport.PortFile], target: Path) -> None:
    """Write the plugin's current state, taken through the test port, to a file a scenario can load."""
    if port is None:
        raise LoaderError("--save-state needs the plugin's test port, which only debug builds open")
    reply = testport.request(port.port, {"command": "getState"})
    target.write_bytes(base64.b64decode(reply["state"]))
    print(f"saved the plugin's state to {target}")


def _screenshot(daw_adapter: Daw, plan_obj: Plan, folder: Path) -> Optional[Path]:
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


def _outcome(recording: Recording, output: Optional[str], probe: Optional[str], settings: config.TestSettings) -> scenario.Outcome:
    """Turn what was recorded into an outcome, leaving out the transport notes a probe on the remote port also hears."""
    transport_notes = [note for note in (settings.play_note, settings.stop_note) if note is not None]
    echoed = transport_notes if probe is not None and probe == settings.remote_port else []
    played = midi.notes(recording.events, output) if output else []
    routed = midi.notes(recording.events, probe, ignore=echoed) if probe else None
    return scenario.Outcome(notes=played, routed_notes=routed, status=recording.status)


def _write_report(folder: Path, outcome: scenario.Outcome, found: list[str], image: Optional[Path]) -> Path:
    """Write what the test saw and what failed to report.json in the results folder."""
    report = folder / "report.json"
    contents = {
        "passed": not found,
        "failures": found,
        "notes": outcome.notes,
        "routed_notes": outcome.routed_notes,
        "status": outcome.status,
        "crash_reports": outcome.crash_reports,
        "log_errors": outcome.log_errors,
        "screenshot": str(image) if image else None,
    }
    report.write_text(json.dumps(contents, indent=2) + "\n", encoding="utf-8")
    return report


def _print_result(outcome: scenario.Outcome, found: list[str], report: Path) -> int:
    """Print what the plugin played and each failure; exit status 1 when anything failed."""
    print(f"played notes: {outcome.notes}")
    if outcome.routed_notes is not None:
        print(f"routed notes: {outcome.routed_notes}")
    if outcome.status is not None:
        print("status: " + ", ".join(f"{key} {value}" for key, value in outcome.status.items() if key != "ok"))
    print(f"report: {report}")
    if not found:
        print("test passed")
        return 0
    for line in found:
        sys.stderr.write(f"run-plugin: test failed: {line}\n")
    return 1


def _run_test(req: args.Request, cwd: Path) -> int:
    """Build and open the plugin in its DAW, play it, record what it does, and judge that against the scenario."""
    plan_obj = plan.resolve(req, cwd)
    if plan_obj.daw is None:
        raise LoaderError("run-plugin test plays the plugin in a DAW; a standalone app is not tested")
    settings = (config.load(plan_obj.root) or config.ProjectConfig(root=plan_obj.root)).test
    case = _test_scenario(req, cwd, settings)
    daw_adapter = daws.get(plan_obj.daw)
    started = time.time()

    loaded = _run_run(req, cwd)
    if loaded != 0:
        return loaded

    port = testport.wait_for_port(plan_obj.plugin_name, PORT_WAIT)
    if port is None:
        print(f"note: {plan_obj.plugin_name} opened no test port, so its state and status are not checked (only debug builds open one)")
    if case.state is not None:
        _load_test_state(port, case.state)
    output, probe = _listened_ports(plan_obj, settings)
    sources = [source for source in (output, probe) if source is not None]
    watch = daw_adapter.watch_load()

    recording = _play(daw_adapter, settings, case, sources, port)
    print(recording.started_by)

    folder = history.test_folder(plan_obj.root)
    image = _screenshot(daw_adapter, plan_obj, folder) if case.screenshot else None
    if req.save_state:
        _save_test_state(port, (cwd / req.save_state).resolve())

    outcome = _outcome(recording, output, probe, settings)
    outcome.crash_reports = daw_adapter.crash_reports_since(started)
    outcome.log_errors = daw_adapter.log_errors_since(watch, plan_obj.plugin_name)
    outcome.daw_running = daw_adapter.is_running()
    found = scenario.failures(case, outcome)
    return _print_result(outcome, found, _write_report(folder, outcome, found, image))


def main(argv: list[str]) -> int:
    """Parse arguments and dispatch to the appropriate command handler."""
    try:
        req = args.parse(argv)
    except UsageError as err:
        sys.stderr.write(f"run-plugin: {err}\n")
        sys.stderr.write("See 'run-plugin help' for usage.\n")
        return 2
    except LoaderError as err:
        sys.stderr.write(f"run-plugin: {err}\n")
        return 1

    cwd = Path.cwd()
    try:
        if req.command == "help":
            return _run_help(req)
        if req.command == "show":
            return _run_show(req, cwd)
        if req.command == "quit":
            return _run_quit(req, cwd)
        if req.command == "init":
            return _run_init(req, cwd)
        if req.command == "set":
            return _run_set(req, cwd)
        if req.command == "test":
            return _run_test(req, cwd)
        if req.command == "tool":
            return _run_tool(req, cwd)
        return _run_run(req, cwd)
    except UsageError as err:
        sys.stderr.write(f"run-plugin: {err}\n")
        sys.stderr.write("See 'run-plugin help' for usage.\n")
        return 2
    except LoaderError as err:
        sys.stderr.write(f"run-plugin: {err}\n")
        return 1
