"""REAPER DAW adapter: found, quit and opened, with sessions opened as they are."""

from juceloader.daws.macapp import MacDaw


class Reaper(MacDaw):
    """DAW adapter for REAPER. Its projects are not read or edited by run-plugin, so the plugin is added by hand."""

    name = "reaper"
    aliases = ("reaper",)
    title = "REAPER"
    session_extensions = (".rpp",)
    formats = ("vst3", "au")
    bundle_id = "com.cockos.reaper"
    process_name = "REAPER"
    app_glob = "REAPER*.app"
    app_env = "JUCELOADER_REAPER_APP"
    dont_save_key = "n"
    dont_save_command = False
