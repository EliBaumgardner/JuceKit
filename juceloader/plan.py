"""Execution plan resolution combining request, config and project on disk."""

from dataclasses import dataclass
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


def resolve(request: Request, cwd: Path) -> Plan:
    """Resolve a command-line request into an execution plan."""
    reasons: dict[str, str] = {}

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
