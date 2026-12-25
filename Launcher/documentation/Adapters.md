# Adding a DAW

A DAW adapter tells JuceLoader how to drive one DAW: find it, quit it, open it, and read and edit its session files. Everything else (the words, the plan, the build, the record of launches) is shared, so supporting another DAW means writing one adapter and registering it. The [architecture overview](Architecture.md) shows where adapters sit in a run.

## The interface

An adapter is a subclass of `juceloader.daws.base.Daw`.

**Class attributes**

| Attribute | Holds | Ableton's value |
|---|---|---|
| `name` | the name used in settings and the launch record | `"ableton"` |
| `aliases` | every word that names it on the command line, lower case | `("ableton", "live", "abletonlive")` |
| `title` | the name printed to the user | `"Ableton Live"` |
| `session_extensions` | the suffixes of its session files, used to pick the DAW from a dev set | `(".als",)` |
| `formats` | the plugin formats it loads, from `formats.PLUGIN_FORMATS` | `("vst3", "au")` |
| `editable_formats` | the formats whose session entries the adapter can rewrite or add | `("vst3",)` |
| `checked_formats` | the formats whose loading the adapter can confirm after opening the DAW | `("vst3",)` |

For a DAW that is an ordinary macOS application, `MacDaw` also takes the attributes listed under [The macOS base class](#the-macos-base-class).

**Methods**, in the order a run calls them

| Method | Does |
|---|---|
| `find_app()` | Returns the newest installed copy of the app, or None. Find it by what it is (a bundle id, a known name pattern) rather than a fixed path, so any edition in any folder works. |
| `is_running()`, `quit(timeout)` | Asks the DAW to quit the way the user would, answers its save dialog with Don't Save when one appears (a dev set is a fresh start each run), and waits. `MacDaw` implements both for any application with a bundle id. Returns False if it is still open after `timeout` seconds, which stops the run before anything is built. |
| `plugin_formats_in_session(session, plugin_name, codes)` | Reads a session file without the DAW and returns a `SessionHolding`: `loadable`, the formats of the named plugin it holds that the build can load; `stale`, formats found by name but saved under other manufacturer and plugin codes than `codes`, with the codes they were saved with; and `expected`, the `codes` it was given. `codes` is a `PluginCodes` read from the build folder, or None when it records none, in which case every instance found by name is loadable. A format whose saved identity the adapter cannot read is matched by name. |
| `install_plugin(session, plugin_name, codes, fmt)` | Edits the session file, which the DAW does not have open, so it holds an instance of the plugin that loads with `codes`: it rewrites the saved identity of the instances it has, or adds one. Returns a line saying what changed. Writes the file all at once. Raises `LoaderError` when it cannot, and leaves the file alone. The caller keeps a copy of the file first. |
| `watch_load()` | Called just before `open`, for a format in `checked_formats`. Returns a mark of where the DAW's log stands, so `confirm_load` reads only what the DAW writes afterwards. |
| `open(session)` | Starts the DAW on `session`, or on a new empty session when it is None. |
| `confirm_load(watch, plugin_name, codes, timeout)` | Waits up to `timeout` seconds for the DAW to say whether it loaded the plugin. Returns a `LoadVerdict(loaded, text)`, or None when it said neither. A failed verdict makes the run exit with status 1. |

`run-plugin test` uses five more. The base class gives each a default, so an adapter that leaves them alone still runs; only a test in its DAW stops:

| Method | Does |
|---|---|
| `start_playback(settings)` | Starts the DAW's transport, using the project's `[test]` settings (`config.TestSettings`). Returns a line saying how. The default raises `LoaderError`. |
| `stop_playback(settings)` | Stops it. The default raises `LoaderError`. |
| `log_errors_since(watch, plugin_name)` | The lines the DAW logged since `watch_load` that report an error naming the plugin. The default returns none. |
| `crash_reports_since(since)` | The names of the DAW's crash reports written since a time. `MacDaw` implements it. |
| `plugin_window(plugin_name)` | The window number of the plugin's editor window, or None. `MacDaw` implements it. |

## The macOS base class

Most DAWs are ordinary macOS applications, and `juceloader.daws.macapp.MacDaw` implements `find_app`, `is_running`, `quit` and `open` for them. A subclass sets `bundle_id`, `process_name` (the name its process runs under, which its windows and crash reports carry, such as `Live`), `app_glob` (the pattern of its app folders), `app_env` (the environment variable that names a particular copy) and, if its Don't Save button has another shortcut than Command-D, `dont_save_key` and `dont_save_command`. `MacDaw` leaves sessions unread and unedited, so a run opens the session and says the plugin is to be added by hand; `daws/logic.py` and `daws/reaper.py` are complete adapters of that kind. `MacDaw` also finds the DAW's crash reports and its plugin windows by `process_name`; a plugin window is one whose title starts with the plugin's name followed by `plugin_window_suffix`, which is empty unless the subclass sets it (`Ableton` sets `/`, since Live names a plugin window `<device>/<track>`). `Ableton` adds session reading, editing and log checking, and starting and stopping Live's transport for a test.

## Registering it

Add the class to `ADAPTERS` in `juceloader/daws/__init__.py`. Its name and aliases then work on the command line, `run-plugin init --daw` accepts it, `daws.installed()` offers it when it is the only DAW on the machine, and its session files decide the DAW for a dev set. Add it to the `daws` page in `juceloader/help.py` and to the README's limitations.

## Loading a plugin

An adapter does not talk to a running DAW, and nothing is installed in it. A run quits the DAW, builds, calls `install_plugin` when `plugin_formats_in_session` shows the set's plugin stale or missing, and only then opens the DAW. A DAW whose session files cannot be edited leaves `editable_formats` empty, and a run then opens the set and says the plugin has to be added by hand. A DAW with no log to read leaves `checked_formats` empty, and a run then ends when the DAW has been opened.

## Testing it

Keep the parts that need the DAW thin, and test the rest. Reading a session file is the part most worth a test: write a small session file in the format the DAW saves (see `make_live_set` in `tests/support.py`) and check that `plugin_formats_in_session` finds each format and ignores other plugins, and that `install_plugin` leaves a set in which `plugin_formats_in_session` reports the plugin loadable. See `tests/test_ableton_edit.py`. The quit and the finding of an app are shared, and `tests/test_appctl.py` tests them against scripted commands, so a `MacDaw` subclass needs a test only for what it sets itself.
