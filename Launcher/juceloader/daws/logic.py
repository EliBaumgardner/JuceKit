"""Logic Pro DAW adapter: found, quit and opened, with sessions opened as they are."""

from juceloader.daws.macapp import MacDaw


class Logic(MacDaw):
    """DAW adapter for Logic Pro. Its projects are packages that run-plugin does not read or edit, so the plugin is added by hand."""

    name = "logic"
    aliases = ("logic", "logicpro")
    title = "Logic Pro"
    session_extensions = (".logicx",)
    formats = ("au",)
    bundle_id = "com.apple.logic10"
    process_name = "Logic Pro"
    app_glob = "Logic Pro*.app"
    app_env = "JUCELOADER_LOGIC_APP"
