# Adding a DAW

A DAW adapter tells JuceLoader how to drive one DAW: find it, quit it, open it, read its session files, and get a plugin loaded onto a track. Everything else (the words, the plan, the build, the record of launches) is shared, so supporting another DAW means writing one adapter and registering it. The [architecture overview](Architecture.md) shows where adapters sit in a run.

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

**Methods**, in the order a run calls them

| Method | Does |
|---|---|
| `find_app()` | Returns the newest installed copy of the app, or None. Find it by what it is (a bundle id, a known name pattern) rather than a fixed path, so any edition in any folder works. |
| `integration_present()` | Says whether the part that loads plugins on request has ever been installed, current or not. A run that has to install it for the first time doesn't wait for a reply, because the user hasn't been able to turn it on yet. |
| `integration_installed()` | Says whether that part is in place and current. |
| `install_integration()` | Puts it in place and returns the lines to print, including any step the user must take once inside the DAW. |
| `is_running()`, `quit(timeout)` | Asks the DAW to quit the way the user would, so its own save dialog appears, and waits. Returns False if it is still open after `timeout` seconds, which stops the run before anything is built. |
| `plugin_formats_in_session(session, plugin_name)` | Reads a session file without the DAW and returns the formats of the named plugin it holds, as format names. |
| `request_load(plugin_name, fmt)` | Arranges for a new track with the plugin in that format to be added once the DAW has opened its session. Returns an id for the request. |
| `open(session)` | Starts the DAW on `session`, or on a new empty session when it is None. |
| `wait_for_reply(request_id, timeout)` | Waits for the outcome of the request and returns it as a dict with at least `status` (`"loaded"`, `"not-found"` or `"error"`) and `message`, or None on timeout. |

`request_load` is called before `open`, so an adapter whose DAW takes the request at launch (a script passed on the command line, say) can keep it and use it in `open`.

## Registering it

Add the class to `ADAPTERS` in `juceloader/daws/__init__.py`. Its name and aliases then work on the command line, `run-plugin init --daw` accepts it, `daws.installed()` offers it when it is the only DAW on the machine, and its session files decide the DAW for a dev set. Add it to the `daws` page in `juceloader/help.py` and to the README's limitations.

## Loading a plugin, by DAW

How `request_load` works is the part that differs most between DAWs.

- **Ableton Live** can't be told from outside, so its adapter installs a control-surface script into Live's User Library and leaves it a request file. See section 4 of the architecture overview.
- **Reaper** can run a Lua script given on its command line, and its scripting API can add a track and load a plugin by name, so `request_load` can write the script and `open` can pass it.
- **Bitwig Studio** loads controller extensions, whose API can insert a VST3 device by id.
- **Logic Pro** loads only Audio Units and offers little to script. An adapter would open a template project saved once by hand.

## Testing it

Keep the parts that need the DAW thin, and test the rest. Reading a session file is the part most worth a test: write a small session file in the format the DAW saves (see `make_live_set` in `tests/support.py`) and check that `plugin_formats_in_session` finds each format and ignores other plugins.
