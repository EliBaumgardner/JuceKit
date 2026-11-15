"""Command-line interface entry point and command dispatch."""

import subprocess
import sys
import time
from pathlib import Path
from typing import Optional

from juceloader import args, build, config, daws, help, history, plan, project
from juceloader.errors import LoaderError, UsageError
from juceloader.plan import Plan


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
        in_set = daw_adapter.plugin_formats_in_session(p.session, p.plugin_name)
        if in_set:
            fmts = ", ".join(sorted(in_set))
            print(f"dev set holds: {p.plugin_name} as {fmts}")
        else:
            print(f"dev set holds: no instances of {p.plugin_name}")
        if p.format in in_set:
            print("action:        reopening dev set (no track added)")
        else:
            print(f"action:        will add a track with {p.plugin_name} as {p.format}")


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


def _run_init(req: args.Request, cwd: Path) -> int:
    """Initialise project configuration, display the plan and ensure integration is installed."""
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

    b_dir = project.find_build_dir(root, override=cfg.build_dir)
    if b_dir:
        found_plugins = project.find_plugins(b_dir)
        if len(found_plugins) == 1 and not cfg.plugin_target:
            cfg.plugin_target = found_plugins[0].target
            cfg.plugin_name = found_plugins[0].product

    config.save(cfg)

    plan_obj = plan.resolve(req, cwd)
    print_plan(plan_obj)

    if plan_obj.daw:
        daw_adapter = daws.get(plan_obj.daw)
        if not daw_adapter.integration_installed():
            lines = daw_adapter.install_integration()
            for line in lines:
                print(line)

    return 0


def _run_set(req: args.Request, cwd: Path) -> int:
    """Configure or clear the dev set session for a project."""
    if req.project:
        cfg = config.find_by_name(req.project)
        if cfg is None:
            raise LoaderError(f"unknown project '{req.project}'. Run 'run-plugin init' inside the project first.")
        root = cfg.root
    else:
        root = project.find_root(cwd)
        if root is None:
            raise LoaderError(f"not inside a git repository: {cwd}. Run inside a project or name one.")
        cfg = config.load(root) or config.ProjectConfig(root=root)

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
        subprocess.run(
            ["osascript", "-e", f'tell application "{app_path}" to quit'],
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
            check=False,
        )
        start = time.time()
        while time.time() - start < 10.0:
            res = subprocess.run(
                ["pgrep", "-f", f"{app_path}/Contents/MacOS/"],
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
                check=False,
            )
            if res.returncode != 0:
                break
            time.sleep(0.25)
        subprocess.run(["open", str(app_path)], check=True)
        return 0

    daw_adapter = daws.get(plan_obj.daw)
    if plan_obj.format not in daw_adapter.formats:
        raise LoaderError(f"DAW {daw_adapter.title} does not support format {plan_obj.format}")
    if daw_adapter.find_app() is None:
        raise LoaderError(f"{daw_adapter.title} is not installed")

    was_present = daw_adapter.integration_present()
    setup_lines: list[str] = []
    if not daw_adapter.integration_installed():
        setup_lines = daw_adapter.install_integration()
        for line in setup_lines:
            print(line)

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

    if plan_obj.session is None:
        track_needed = True
    else:
        formats_in_set = daw_adapter.plugin_formats_in_session(plan_obj.session, plan_obj.plugin_name)
        track_needed = plan_obj.format not in formats_in_set

    if track_needed:
        print(f"adding a track with {plan_obj.plugin_name} as {plan_obj.format}")
        req_id = daw_adapter.request_load(plan_obj.plugin_name, plan_obj.format)
    else:
        print(f"dev set already holds {plan_obj.plugin_name} as {plan_obj.format}; reopening it")
        req_id = None

    daw_adapter.open(plan_obj.session)

    if track_needed:
        if not was_present:
            print(f"{daw_adapter.title} is open; the track is added once the JuceLoader control surface is on:")
            for line in setup_lines:
                print(line)
            return 1

        reply = daw_adapter.wait_for_reply(req_id, 180.0)
        if reply is None:
            print(f"{daw_adapter.title} did not answer; the JuceLoader control surface needs enabling:")
            for line in daw_adapter.install_integration():
                print(line)
            return 1
        if reply.get("status") == "loaded":
            msg = f"loaded {plan_obj.plugin_name}"
            if reply.get("track"):
                msg += f" onto track {reply['track']}"
            if not reply.get("format_known", True):
                msg += " (note: format could not be verified from Live browser)"
            print(msg)
        else:
            err_msg = reply.get("message", "unknown error")
            candidates = reply.get("candidates", [])
            sys.stderr.write(f"run-plugin: failed to load plugin: {err_msg}\n")
            if candidates:
                sys.stderr.write(f"run-plugin: candidates: {candidates}\n")
            return 1

    history.record(plan_obj.root, plan_obj.daw, plan_obj.format)
    return 0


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
        if req.command == "init":
            return _run_init(req, cwd)
        if req.command == "set":
            return _run_set(req, cwd)
        return _run_run(req, cwd)
    except UsageError as err:
        sys.stderr.write(f"run-plugin: {err}\n")
        sys.stderr.write("See 'run-plugin help' for usage.\n")
        return 2
    except LoaderError as err:
        sys.stderr.write(f"run-plugin: {err}\n")
        return 1
