"""Execution plan resolution combining request, config and project on disk."""

import shlex
from dataclasses import dataclass, replace
from pathlib import Path
from typing import Optional

from juceloader import config, daws, formats, history, project
from juceloader.args import Request
from juceloader.errors import LoaderError


@dataclass
class Plan:
    """Execution plan describing what to build and where to open it."""

    root: Path
    plugin_target: str
    plugin_name: str
    format: str
    target: str
    build_dir: Path
    daw: Optional[str]
    session: Optional[Path]
    reasons: dict[str, str]


@dataclass
class ToolPlan:
    """What a tool run builds and opens: an application target, the bundle it makes and the arguments it is opened with."""

    root: Path
    target: str
    build_dir: Path
    app_path: Optional[Path]
    args: list[str]
    reasons: dict[str, str]
    keep_open: bool = False


def _find_project(request: Request, cwd: Path, reasons: dict[str, str]) -> tuple[Path, Optional[config.ProjectConfig]]:
    """Find the project root and its stored settings, recording why."""
    if request.project is not None:
        cfg = config.find_by_name(request.project)
        if cfg is None:
            all_projs = config.all_projects()
            if all_projs:
                known = ", ".join(sorted(p.root.name for p in all_projs))
                raise LoaderError(
                    f"unknown project '{request.project}'; known projects: {known}. Run 'run-plugin init' inside the project."
                )
            raise LoaderError(
                f"unknown project '{request.project}'; no projects initialised yet. Run 'run-plugin init' inside the project."
            )
        root = cfg.root
        reasons["project"] = f"named on command line as '{request.project}'"
    else:
        root_opt = project.find_root(cwd)
        if root_opt is None:
            raise LoaderError(f"not inside a git repository: {cwd}. Run inside a project or specify a project name.")
        root = root_opt
        reasons["project"] = "current folder"
        cfg = config.load(root)

    return root, cfg


def _find_build_dir(request: Request, root: Path, cfg: Optional[config.ProjectConfig], reasons: dict[str, str]) -> Path:
    """Find the project's build folder, recording why."""
    override_dir = cfg.build_dir if cfg and cfg.build_dir is not None and request.build_config is None else None
    build_dir = project.find_build_dir(root, request.build_config, override=override_dir)
    if build_dir is None:
        looked_for = f"cmake-build-{request.build_config}" if request.build_config else "cmake-build-debug"
        raise LoaderError(f"build folder '{looked_for}' not found in {root}; configure the project with CMake first.")

    if request.build_config is not None:
        reasons["build_dir"] = f"requested '{request.build_config}' build configuration"
    elif cfg and cfg.build_dir is not None:
        reasons["build_dir"] = "set in config"
    else:
        reasons["build_dir"] = "first build folder found"

    return build_dir


def _locate(request: Request, cwd: Path, reasons: dict[str, str]) -> tuple[Path, Optional[config.ProjectConfig], Path]:
    """Find the project root, its stored settings and its build folder, recording why each was chosen."""
    root, cfg = _find_project(request, cwd, reasons)
    return root, cfg, _find_build_dir(request, root, cfg, reasons)


def resolve(request: Request, cwd: Path) -> Plan:
    """Resolve a command-line request into an execution plan."""
    reasons: dict[str, str] = {}
    root, cfg, build_dir = _locate(request, cwd, reasons)

    plugins = project.find_plugins(build_dir)
    if not plugins:
        raise LoaderError(f"no plugins found in {build_dir}")

    selected_plugin = None
    if cfg and cfg.plugin_target:
        for item in plugins:
            if item.target == cfg.plugin_target:
                selected_plugin = item
                break
        if selected_plugin is None:
            raise LoaderError(f"configured plugin target '{cfg.plugin_target}' not found in {build_dir}")
        reasons["plugin"] = f"target '{selected_plugin.target}' set in config"
    elif len(plugins) == 1:
        selected_plugin = plugins[0]
        reasons["plugin"] = f"only plugin in {build_dir.name}"
    else:
        targets_str = ", ".join(sorted(p.target for p in plugins))
        raise LoaderError(f"multiple plugin targets in {build_dir.name} ({targets_str}); choose one with 'run-plugin init'")

    plugin_target = selected_plugin.target
    plugin_name = (cfg.plugin_name if cfg and cfg.plugin_name else None) or selected_plugin.product

    requested_fmt = request.format or (cfg.format if cfg else None)
    fmt = project.choose_format(selected_plugin.formats, requested_fmt)
    if request.format is not None:
        reasons["format"] = f"requested on command line ('{request.format}')"
    elif cfg and cfg.format is not None:
        reasons["format"] = f"set in config ('{cfg.format}')"
    else:
        reasons["format"] = "default"

    target = f"{plugin_target}_{formats.FORMATS[fmt].target_suffix}"

    if fmt == "standalone":
        session = None
        daw = None
        reasons["daw"] = "standalone needs no DAW"
    else:
        if cfg and cfg.dev_set is not None:
            if not cfg.dev_set.exists():
                raise LoaderError(f"dev set does not exist: {cfg.dev_set}")
            session = cfg.dev_set
        else:
            session = None

        most_used = history.most_used_daw(root)
        if request.daw is not None:
            daw = request.daw
            reasons["daw"] = f"requested on command line ('{request.daw}')"
        elif cfg and cfg.daw is not None:
            daw = cfg.daw
            reasons["daw"] = f"set in config ('{cfg.daw}')"
        elif most_used is not None:
            daw = most_used
            reasons["daw"] = "most used DAW for this project"
        elif session is not None and daws.for_session(session) is not None:
            daw = daws.for_session(session)
            reasons["daw"] = f"dev set is a {session.suffix} file"
        else:
            installed = daws.installed()
            if not installed:
                raise LoaderError("no supported DAW installed")
            if len(installed) == 1:
                daw = installed[0]
                reasons["daw"] = "only supported DAW installed"
            else:
                daw_list = ", ".join(installed)
                raise LoaderError(f"multiple DAWs installed ({daw_list}); specify one with e.g. 'run-plugin {installed[0]}'")

    return Plan(
        root=root,
        plugin_target=plugin_target,
        plugin_name=plugin_name,
        format=fmt,
        target=target,
        build_dir=build_dir,
        daw=daw,
        session=session,
        reasons=reasons,
    )


def runs_as_tool(request: Request, cwd: Path) -> bool:
    """Whether a plain run of this project opens its application: it points at another project's, or its build folder holds no plugin but an application."""
    root, cfg = _find_project(request, cwd, {})
    if cfg and cfg.app_project:
        return True
    override_dir = cfg.build_dir if cfg and cfg.build_dir is not None and request.build_config is None else None
    build_dir = project.find_build_dir(root, request.build_config, override=override_dir)
    if build_dir is None or project.find_plugins(build_dir):
        return False
    return bool((cfg and cfg.app_target) or project.find_apps(build_dir))


def _choose_app_target(cfg: Optional[config.ProjectConfig], apps: list[project.App], build_dir: Path, reasons: dict[str, str]) -> str:
    """Pick the application target: the one the project's settings name, else the only application the build folder holds."""
    if cfg and cfg.app_target:
        reasons["app"] = f"target '{cfg.app_target}' set in config"
        return cfg.app_target
    if len(apps) == 1:
        reasons["app"] = f"only application in {build_dir.name}"
        return apps[0].target
    if not apps:
        raise LoaderError(
            f"no built application in {build_dir.name}; name its CMake target with 'run-plugin init --app TARGET', or, when another project builds it, 'run-plugin init --app-project NAME'"
        )
    names = ", ".join(sorted(app.target for app in apps))
    raise LoaderError(f"multiple applications in {build_dir.name} ({names}); choose one with 'run-plugin init --app TARGET'")


def resolve_tool(request: Request, cwd: Path) -> ToolPlan:
    """Resolve a tool request into the application to build and open and the arguments to open it with."""
    reasons: dict[str, str] = {}
    root, cfg = _find_project(request, cwd, reasons)
    if cfg and cfg.app_project:
        host = replace(request, project=cfg.app_project)
        result = resolve_tool(host, cwd)
        result.reasons["project"] = f"{result.reasons['project']}; {root.name} points at it"
        return result
    build_dir = _find_build_dir(request, root, cfg, reasons)
    apps = project.find_apps(build_dir)
    target = _choose_app_target(cfg, apps, build_dir, reasons)
    app_path = next((app.path for app in apps if app.target == target), None)

    if request.tool_args is not None:
        app_args = request.tool_args
        reasons["args"] = "given after --"
    elif cfg and cfg.app_args:
        app_args = shlex.split(cfg.app_args)
        reasons["args"] = "set in config"
    else:
        app_args = []
        reasons["args"] = "none"

    return ToolPlan(
        root=root, target=target, build_dir=build_dir, app_path=app_path,
        args=app_args, reasons=reasons, keep_open=cfg is not None and cfg.app_keep_open,
    )
