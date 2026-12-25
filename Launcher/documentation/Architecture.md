# JuceLoader architecture

This is the technical companion to the [README](../README.md). It follows one run from the words typed to the DAW opening: first the modules and which may call which, then the plan a run is built from, then the run itself, then the conversation with Live, and then a test run, which plays the plugin in Live after a run has opened it. Writing support for another DAW is covered in [Adding a DAW](Adapters.md).

## 1. The modules

Everything is in the `juceloader` package, in Python's standard library only, so that installing JuceLoader means cloning JuceKit and linking one file. The one exception is `juceloader/native/jlhelper.swift`, because the standard library cannot open MIDI ports or list another app's windows; `native` compiles it with `swiftc` the first time a test needs it. `bin/run-plugin` puts the checkout on `sys.path` and calls `cli.main`.

| Module | Holds | Calls |
|---|---|---|
| `args` | `parse`, which turns the words after `run-plugin` into a `Request` | `formats`, `daws` (to recognise names) |
| `formats` | `FORMATS`: for each of vst3, au and standalone, its CMake target suffix, the folder and extension JUCE builds it as, and where it installs | nothing |
| `project` | what is found on disk: the project root, the build folder, the plugins built in it, the format to use | `formats`, git, cmake |
| `config` | `ProjectConfig`, one project's settings, saved outside the project | `project` (for names) |
| `paths` | `state_dir`, the folder JuceLoader keeps what it writes between runs in | nothing |
| `history` | the launch record, and each project's most used DAW | `paths` |
| `plan` | `resolve`, which combines a `Request` with the settings, the record and the disk into a `Plan` | `project`, `config`, `history`, `daws` |
| `build` | running the CMake build, checking the installed copy, refreshing the Audio Unit cache | `formats`, cmake |
| `appctl` | quitting macOS applications: the quit request, answering a save dialog with Don't Save, waiting for the app to go, and whether an app is running | `osascript`, `lsappinfo`, `pgrep` |
| `native` | the Swift helper: `helper_path` compiles `native/jlhelper.swift` into the state folder's `bin/`, named by a hash of its source, and `run_helper` and `start_helper` run it. The helper lists MIDI sources and destinations, records sources, sends bytes to a destination, and lists an app's windows by title | `swiftc`, `paths` |
| `midi` | recording and sending MIDI through the helper: `Recorder`, `send`, `sources`, and `notes`, which turns a recording into the pitches one source played | `native` |
| `testport` | the client for a plugin's test port: finding the file a running plugin wrote, JUCE's `InterprocessConnection` framing, one request, and the three requests a plugin answers (`status`, `get_state`, `set_state`) | sockets, `paths` |
| `scenario` | what a test expects, read from a scenario file, and `failures`, which judges an `Outcome` against it | nothing |
| `daws` | the adapter registry; `daws.base.Daw`, the interface each DAW implements; `daws.macapp.MacDaw`, finding, quitting and opening a DAW by its bundle id, its crash reports and its windows by process name; `daws.ableton` (which also starts and stops Live's transport and reads errors from its log), `daws.logic`, `daws.reaper` | `appctl`, `native`, `midi`, the DAW's app |
| `session` | `SessionAction` and `action`, which decides what a run does with the dev set from what the set holds | `project`, `daws`, `plan` |
| `testrun` | `run`, a test: the order of its steps, the recording, the screenshot, the outcome and the report | `testport`, `midi`, `scenario`, `daws`, `config`, `history` |
| `cli` | `main`: one function per command, and the order a run's steps happen in | everything above |
| `help` | the text `run-plugin help` prints | nothing |

The direction is fixed: `cli` calls `plan`, `plan` calls the modules that find things, and none of those call back up. `plan.resolve` only reads (the disk, the settings, the launch record, which DAWs are installed), and only `cli` calls the functions that build, quit, open or install anything. That is what lets `run-plugin show` and the tests run a whole plan without side effects.

## 2. The plan

`plan.resolve(request, cwd)` decides everything a run needs before anything happens, and records a reason for each decision in `Plan.reasons`. `run-plugin show` prints the plan and stops; a run prints its first two lines and carries on. The decisions are made in this order, because each needs the one before:

1. **Project root.** A name typed on the command line is looked up among the projects `init` has recorded (`config.find_by_name`). Otherwise the root is the git repository around `cwd` (`project.find_root`), and from inside a submodule, the repository that contains it.
2. **Build folder.** `project.find_build_dir` takes the first folder holding a `CMakeCache.txt`, in this order: `cmake-build-debug`, `cmake-build-release`, any other `cmake-build-*`, `build`. `debug` or `release` on the command line names `cmake-build-debug` or `cmake-build-release` instead, and otherwise `build_dir` in the settings names a folder. JuceLoader never configures a new folder: a JUCE project that installs its plugin on build should have one build folder per configuration, or the installed plugin could silently come from either.
3. **Plugin.** `project.find_plugins` reads JUCE's output. `juce_add_plugin(KitCat ...)` builds into `KitCat_artefacts/<Config>/<Format>/`, so the folder name gives the CMake target and the file inside it gives the product name, which is the name the DAW shows. This is why the repository's own name never matters. A build folder where nothing has been built yet falls back to the targets `cmake --build <folder> --target help` lists. With more than one plugin, the settings must name one.
4. **Format.** `project.choose_format`: VST3 if the plugin builds it; otherwise its only plugin format; standalone only when it is all there is. The build target is the plugin target plus the format's suffix, such as `KitCat_VST3`.
5. **Session.** The dev set from the settings, or none, meaning a new empty session.
6. **DAW.** In order: the command line, the settings, the DAW the project was launched with most often (`history.most_used_daw`), the DAW whose session file the dev set is (`daws.for_session`), the only supported DAW installed (`daws.installed`). Standalone runs have no DAW.

## 3. A run

`cli` carries out a DAW run in this order:

1. **Resolve the plan** and check that the DAW is installed and loads that format.
2. **Quit the DAW** (`Daw.quit`). If the DAW's save dialog appears, `appctl.press_dont_save` answers it with Don't Save: it clicks a button named Don't Save, Discard, Delete, Close Without Saving or No if System Events can see one, and otherwise types the DAW's shortcut (Command-D, or N for REAPER). It waits two seconds before the first answer and tries up to three times. `MacDaw` does this for every DAW, finding the running app by bundle id so any edition or version is quit. The build comes after the quit because building installs the plugin over the copy the DAW has loaded. If the DAW does not close, the run stops with nothing built.
3. **Build** the target (`build.build`). The project installs the plugin itself, through JUCE's `COPY_PLUGIN_AFTER_BUILD`. `build.install_warning` compares the installed copy with the one just built and says so if the DAW would load an older one. After an Audio Unit build, `build.refresh_audio_units` makes macOS reread its Audio Units, because it otherwise keeps serving the copy it validated before.
4. **Make the set agree with the build.** `project.read_codes` reads the manufacturer and plugin codes the build folder is now configured with, and `Daw.plugin_formats_in_session` lists what the dev set holds of the plugin as a `SessionHolding`: formats that will load, and formats saved under other codes. `session.action` turns the holding into one of four actions (`SessionAction`): reopen the set as it is; update it, when the requested format is held under other codes; add the plugin to it, when it holds none; or leave that to the user, when there is no dev set or the adapter cannot edit that format. For an update or an add, `history.backup_session` copies the set into the state folder, then `Daw.install_plugin` edits the file. The DAW is not running, so nothing else has the file open.
5. **Open the DAW** (`Daw.open`) on the dev set, or on a new empty session when there is none. For a format in `Daw.checked_formats`, `Daw.watch_load` first notes where the DAW's log ends.
6. **Record the launch** (`history.record`), which is what lets a later plain `run-plugin` choose the same DAW.
7. **Confirm the load** (`Daw.confirm_load`). The adapter reads what the DAW wrote to its log since step 5 and returns a `LoadVerdict`: loaded, failed, or None when it said neither within a minute. A failure makes the run exit with status 1; no verdict only prints a note, since a dialog in the DAW may be waiting.

A standalone run builds the `_Standalone` target, quits a running copy of the app (`cli._quit_standalone`, found by the path of its executable, since a standalone has no DAW and no save dialog is answered), and opens the new one from the build folder, or stops if the old copy did not close. `run-plugin quit standalone` is the same quit. It records nothing, since no DAW is involved.

## 4. Reading Live's sets

JuceLoader has no conversation with a running Live: nothing is installed in it, and Live cannot be told to load a plugin. It is quit and opened from outside (`Daw.quit`, `Daw.open`), and during the quit `appctl` drives its save dialog through System Events. What it learns from Live is what a saved set holds, which it reads from the file, and, after opening, whether the plugin loaded, which it reads from Live's `Log.txt` (`~/Library/Preferences/Ableton/Live <version>/`). A set that restores a plugin logs `VST3: plugin processor successfully loaded: <vendor> '<name>' ... (cid: {...})` and then `VST3: Restored: <name>`; one that cannot logs `error: VST3: Restore N failed: <name>`. The cid is compared with the class id built from the build's codes.

`Ableton.plugin_formats_in_session` reads the set without Live. A `.als` file is gzipped XML in which each plugin instance is a `PluginDesc` element holding one `Vst3PluginInfo`, `AuPluginInfo` or `VstPluginInfo`, and that element's own name child (`Name`, or `PlugName` for VST2) is the plugin's name. The file is read as a stream, since a set with samples and automation can be tens of megabytes.

A VST3 device also saves its class ID as a `Uid` with four integer fields, and again as the dashed hexadecimal `BranchDeviceId` of its browser source. JUCE builds that ID from two fixed words, then the manufacturer code and the plugin code (`JUCE/modules/juce_audio_processors/utilities/juce_VST3Interface.h`), so `Fields.2` and `Fields.3` are those two codes. Live matches a saved device to an installed plugin by that ID, so a device saved before either code changed cannot load even though its name still matches. The codes of the build come from the `JucePlugin_ManufacturerCode` and `JucePlugin_PluginCode` defines `juce_add_plugin` sets on the target, which `project.read_codes` reads from `compile_commands.json`, then `build.ninja`, then `CMakeFiles/<target>.dir/flags.make`. Only VST3 is checked this way. How Live saves an Audio Unit's identity has not been confirmed, so Audio Units match by name.

`Ableton.install_plugin` edits the set as text, so every byte it does not mean to change stays as Live wrote it. To rewrite an identity (`retarget_vst3`) it replaces the two code fields of each VST3 device named for the plugin, and the `BranchDeviceId` beside them. To add a device (`add_vst3`) it fills `ableton_vst3_device.xml`, a device of the shape Live writes with its parameter list and state left empty for Live to fill in, with fresh pointee ids taken from the set's `NextPointeeId`, and puts it first in the first MIDI track's devices.

## 5. A test run

`testrun.run` is a run followed by a stretch of playback; `cli._run_test` resolves the plan and hands it the run to start. It reads the scenario first (`scenario_for`: the file named on the command line, its length overridden by `--seconds`, or the project's `[test]` settings when no file is named), notes the time for the crash check, and starts the run (`cli._run_run`); a run that exits non-zero ends the test. Then:

1. **The test port.** `testport.wait_for_port` waits up to 20 seconds for a file in the state folder's `ports/` whose `plugin` is the plugin's name and whose `pid` is a live process, newest first. A plugin writes one only if it implements the port (`JuceKit::HostTestPort`, in JuceKit's `Core/Testing/`, which a plugin's processor owns and which listens in debug builds hosted by a DAW). With a scenario state, `load_state` sends it with `testport.set_state`.
2. **What to record.** `listened_ports` lists the MIDI sources through the helper and keeps the plugin's output port (its name, or `output_port`) when it exists, and the probe port, which must exist when it is set. `Daw.watch_load` marks the log again, so the errors read later are the ones written while playing.
3. **Playing.** `play` starts a `midi.Recorder` on those sources and waits for its ready line, then `Daw.start_playback`, sleeps a second, asks the port for its status (`testport.status`), sleeps for the rest of the scenario's length and calls `Daw.stop_playback`; the recorder then finishes on its own. `Ableton.start_playback` sends the mapped play note to `remote_port` when `play_note` is set, and otherwise runs AppleScript that activates Live and presses the space bar; stopping is the same with `stop_note`.
4. **After playing.** `screenshot` asks `Daw.plugin_window` for a window of the DAW's process whose title starts with the plugin's name and the adapter's `plugin_window_suffix`: `<plugin>/` in Live, which names a plugin window `<device>/<track>`, and captures it with `screencapture -l`. `--save-state` writes what `testport.get_state` returns to a file.
5. **Judging.** `outcome` turns the recording into the notes each source played; when the probe is the same IAC bus as `remote_port`, the play and stop notes it echoes are left out. `MacDaw.crash_reports_since` lists the `.ips` and `.crash` files of the DAW's process in `~/Library/Logs/DiagnosticReports` written since the test began, `Ableton.log_errors_since` the log lines since step 2 that say error and name the plugin, and `Daw.is_running` whether Live survived. `scenario.failures` compares that `Outcome` with the scenario, `write_report` writes `report.json` into a fresh `tests/<project>/<time>/` folder, and `print_result` prints it and sets the exit status.

The order matters in two places. The recorder is ready before the transport starts, so the first notes are not lost. The crash check covers the whole test from before the build, because a plugin that crashes Live while loading never reaches playback.

## 6. Settings and records

| Module | File | One entry per |
|---|---|---|
| `config` | `~/.config/juceloader/projects/<project>.ini` | project: its root, plugin target and name, build folder, format, DAW, dev set; its `[test]` section holds the play and stop notes, the remote, output and probe ports and the default length of a test |
| `history` | `~/.local/state/juceloader/launches.tsv` | DAW run: date, project root, DAW, format |
| `history.test_folder` | `~/.local/state/juceloader/tests/<project>/<time>/` | test run: `report.json` and `plugin.png` |
| the plugin | `~/.local/state/juceloader/ports/<plugin>-<pid>-<n>.json` | running plugin instance with an open test port |

Both live outside every project, so a project's repository never changes and other people working on it never see them. A settings file holds only what was set; everything else is worked out again on each run, so renaming a target or building a new format needs no edit. The environment variables that move these folders are listed in the [README](../README.md#files), and the tests use them to work in a temporary folder.

## 7. Tests

`tests/` uses `unittest` from the standard library. `tests/support.py` builds a fake project on disk: a git repository with a build folder and the artefact folders JUCE would make, and a gzipped Live set holding chosen plugin instances. The tests cover the parts that decide, with no DAW involved: reading the words (`test_args`), finding things on disk (`test_project`), reading the build's codes (`test_codes`), quitting an application, finding a DAW and the quit words (`test_appctl`), settings and the launch record (`test_config_history`), reading a Live set (`test_ableton_session`), editing one (`test_ableton_edit`), what a run does with it (`test_session_action`), the plan (`test_plan`), the test port's framing and port files (`test_testport`), reading a MIDI recording and recording through a stand-in helper (`test_midi`), scenarios and their judgement (`test_scenario`), and the choices a test makes around playing: its length, which notes count, which crash reports and log lines are its own (`test_test_run`). Quitting and opening Live need Live itself, so they are checked by `tests/e2e/live_smoke.py`, which is not part of `unittest discover`. It makes two throwaway copies of the dev set (plugin saved under other codes, plugin absent), runs `run-plugin --no-build` on each, and reads the lines Live appends to `~/Library/Preferences/Ableton/Live <version>/Log.txt`: a `VST3: Restore N failed` error is a failure, and a `plugin processor successfully loaded ... (cid: {...})` line with the build's class id, followed by `VST3: Restored: <name>`, is a pass. `test_ableton_log` runs the log reading (`load_verdict`) on lines copied from a real log. `confirm_load` uses the same reading, so a run of `run-plugin` and the check agree by construction on what a loaded plugin looks like; the check still reads the log itself rather than trusting the run's exit status. GitHub Actions (`.github/workflows/launcher.yml` in JuceKit) runs `unittest discover` on macOS with Python 3.9 and 3.13, and `scripts/pre-push` (enabled with `git config core.hooksPath Launcher/scripts`) runs it before each push, adding the Live check when `JUCELOADER_SMOKE_PROJECT` names a project.
