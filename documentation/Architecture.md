# JuceLoader architecture

This is the technical companion to the [README](../README.md). It follows one run from the words typed to the DAW opening: first the modules and which may call which, then the plan a run is built from, then the run itself, and last the conversation with Live. Writing support for another DAW is covered in [Adding a DAW](Adapters.md).

## 1. The modules

Everything is in the `juceloader` package, in Python's standard library only, so that installing JuceLoader means cloning it and linking one file. `bin/run-plugin` puts the checkout on `sys.path` and calls `cli.main`.

| Module | Holds | Calls |
|---|---|---|
| `args` | `parse`, which turns the words after `run-plugin` into a `Request` | `formats`, `daws` (to recognise names) |
| `formats` | `FORMATS`: for each of vst3, au and standalone, its CMake target suffix, the folder and extension JUCE builds it as, and where it installs | nothing |
| `project` | what is found on disk: the project root, the build folder, the plugins built in it, the format to use | `formats`, git, cmake |
| `config` | `ProjectConfig`, one project's settings, saved outside the project | `project` (for names) |
| `history` | the launch record, and each project's most used DAW | nothing |
| `plan` | `resolve`, which combines a `Request` with the settings, the record and the disk into a `Plan` | `project`, `config`, `history`, `daws` |
| `build` | running the CMake build, checking the installed copy, refreshing the Audio Unit cache | `formats`, cmake |
| `daws` | the adapter registry; `daws.base.Daw`, the interface each DAW implements; `daws.ableton` | the DAW's app |
| `cli` | `main`: one function per command, and the order a run's steps happen in | everything above |
| `help` | the text `run-plugin help` prints | nothing |

The direction is fixed: `cli` calls `plan`, `plan` calls the modules that find things, and none of those call back up. `plan.resolve` only reads (the disk, the settings, the launch record, which DAWs are installed), and only `cli` calls the functions that build, quit, open or install anything. That is what lets `run-plugin show` and the tests run a whole plan without side effects.

`integrations/ableton/JuceLoader/__init__.py` is not part of the package. It runs inside Live, in Live's own Python, and talks to `daws.ableton` only through files (section 4).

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
2. **Check the integration** (`Daw.integration_installed`) and install it if missing or out of date. If it was never installed before (`Daw.integration_present`), the user can't have turned it on in the DAW yet, so the run will open the DAW, print the one-time step and stop instead of waiting for a reply in step 7.
3. **Quit the DAW** (`Daw.quit`). Its own save dialog asks about the open session. The build comes after the quit because building installs the plugin over the copy the DAW has loaded. If the quit is cancelled, the run stops with nothing built.
4. **Build** the target (`build.build`). The project installs the plugin itself, through JUCE's `COPY_PLUGIN_AFTER_BUILD`. `build.install_warning` compares the installed copy with the one just built and says so if the DAW would load an older one. After an Audio Unit build, `build.refresh_audio_units` makes macOS reread its Audio Units, because it otherwise keeps serving the copy it validated before.
5. **Read the session.** `Daw.plugin_formats_in_session` lists the formats of the plugin the dev set already holds. A track is needed when the requested format isn't among them, and always for an empty session.
6. **Ask for the track and open the DAW.** If a track is needed, `Daw.request_load` leaves the request before `Daw.open` starts the DAW, so the integration finds it as soon as the session has loaded. Every instance already in the session loads the new build because the DAW starts fresh.
7. **Wait for the reply** (`Daw.wait_for_reply`) and report it.
8. **Record the launch** (`history.record`), which is what lets a later plain `run-plugin` choose the same DAW.

A standalone run builds the `_Standalone` target, quits a running copy of the app, and opens the new one from the build folder. It records nothing, since no DAW is involved.

## 4. Talking to Live

Live can't be told from outside to put a plugin on a track, but its control-surface scripts run inside it with access to its browser and its song. JuceLoader's script and `daws.ableton` share one folder, `~/Library/Application Support/JuceLoader/ableton/`, and two files:

| File | Written by | Holds |
|---|---|---|
| `request.json` | `Ableton.request_load`, before Live opens | an id, the plugin's name, the format, and when it was written |
| `reply.json` | the script, after handling the request | the same id, whether the plugin was loaded, the track it went on, and every browser item that matched the name |

Each file is written to a temporary name and then renamed, so neither side ever reads half a file.

The script checks for a request about once a second, from Live's display update. It waits until it has seen the same request three times in a row, so a set that is still loading is never edited, and it drops requests more than ten minutes old, so a request from a run that was abandoned is not acted on days later. To handle a request it searches Live's plug-in browser for items with the plugin's name, works out each one's format from the words in its browser address and the folders above it (`VST3`, `AU` or `AUv2`, `VST`), creates a MIDI track at the end of the set, selects it, and loads the item onto it. Whatever happens, it writes a reply. The candidates in a failed reply are what to look at when Live names or files a plugin in an unexpected way.

`Ableton.plugin_formats_in_session` reads the set without Live. A `.als` file is gzipped XML in which each plugin instance is a `PluginDesc` element holding one `Vst3PluginInfo`, `AuPluginInfo` or `VstPluginInfo`, and that element's own name child (`Name`, or `PlugName` for VST2) is the plugin's name. The file is read as a stream, since a set with samples and automation can be tens of megabytes.

## 5. Settings and records

| Module | File | One entry per |
|---|---|---|
| `config` | `~/.config/juceloader/projects/<project>.ini` | project: its root, plugin target and name, build folder, format, DAW, dev set |
| `history` | `~/.local/state/juceloader/launches.tsv` | DAW run: date, project root, DAW, format |

Both live outside every project, so a project's repository never changes and other people working on it never see them. A settings file holds only what was set; everything else is worked out again on each run, so renaming a target or building a new format needs no edit. The environment variables that move these folders are listed in the [README](../README.md#files), and the tests use them to work in a temporary folder.

## 6. Tests

`tests/` uses `unittest` from the standard library. `tests/support.py` builds a fake project on disk: a git repository with a build folder and the artefact folders JUCE would make, and a gzipped Live set holding chosen plugin instances. The tests cover the parts that decide, with no DAW involved: reading the words (`test_args`), finding things on disk (`test_project`), settings and the launch record (`test_config_history`), reading a Live set (`test_ableton_session`) and the plan (`test_plan`). Quitting and opening Live and the script inside Live need Live itself.
