<div align="center">

# JuceLoader

**Build a JUCE plugin and hear it in your DAW, with a ergonomic command.**

`run-plugin` builds a JUCE plugin project with CMake, then opens the result: the plugin in Ableton Live on your dev set or a new empty session, or the project's standalone app. It closes the DAW for you, repairs the dev set so the new build loads in it, and tells you whether Live loaded the plugin. Inside a project folder, plain `run-plugin` is usually all you type.

![Python 3.9+](https://img.shields.io/badge/Python_3.9+-1f2328?style=for-the-badge&logo=python&logoColor=white)
![macOS](https://img.shields.io/badge/macOS-1f2328?style=for-the-badge&logo=apple&logoColor=white)
![JUCE](https://img.shields.io/badge/JUCE-1f2328?style=for-the-badge&logo=juce&logoColor=white)
![Ableton Live](https://img.shields.io/badge/Ableton_Live-1f2328?style=for-the-badge)
![MIT License](https://img.shields.io/badge/MIT_License-1f2328?style=for-the-badge)

[Installing](#installing) · [Getting started](#getting-started) · [Commands](#commands) · [How a run decides](#how-a-run-decides) · [The dev set](#the-dev-set) · [Testing in Live](#testing-in-live) · [Ableton Live](#ableton-live) · [Files](#files) · [Architecture](documentation/Architecture.md) · [Adding a DAW](documentation/Adapters.md)

</div>

---

## What it is

Testing a plugin in a DAW means the same steps every time: close the DAW so it lets go of the old plugin, build, wait for the build to install, reopen the DAW, find your test session, and put the plugin on a track if it isn't there yet. `run-plugin` does all of these steps in order, including the last, for a VST3 in Ableton Live: it makes your dev set agree with the build before it opens it. For other DAWs and formats it opens the set as it is.

### What you do, and what you no longer do

You type `run-plugin` and nothing else. You do not close the DAW first, answer its "save changes" dialog, restore a set after changing the plugin's codes, or add the plugin to a track by hand. After the build, `run-plugin` also reads Live's own log and prints whether the plugin loaded, or exits with an error if it did not, so you learn that from the terminal and not by looking at Live.

- **Every run starts from a fresh session.** The open DAW is quit and its save dialog is answered with Don't Save, so changes you made in the open session since the last run are discarded. Save anything you want to keep before running.
- **The dev set is repaired, not just reopened.** Change a plugin's manufacturer or plugin code and the saved copy in the set would no longer load; `run-plugin` rewrites it to match the build, or adds the plugin to the set if it is missing. A copy of the set is kept first.
- **`run-plugin quit` closes the DAW on its own,** for any edition or version of Ableton Live, Logic Pro or REAPER, or the project's standalone app with `run-plugin quit standalone`. Nothing is built.
- **One permission is needed once.** Answering the save dialog uses System Events, so your terminal must be allowed under Privacy & Security, Accessibility and Automation. Without that, the dialog is left for you.

It is a tool on your machine, like CMake itself. A project never refers to it: nothing is added to the project's repository, and anyone who doesn't install it builds the project exactly as before. The one exception is optional: a plugin can open a test port in its debug builds so `run-plugin test` can ask it for its status and state ([A test port in your plugin](#a-test-port-in-your-plugin)).

## Installing

JuceLoader is the `Launcher/` folder of [JuceKit](../README.md). It uses nothing else in JuceKit, and a project does not need JuceKit to be run with it.

**Requirements:** macOS, Python 3.9 or newer (the Xcode command line tools provide it), CMake, and a JUCE project built with CMake.

```bash
git clone https://github.com/EliBaumgardner/JuceKit.git
cd JuceKit
./Launcher/install.sh
```

`install.sh` links `run-plugin` into `~/.local/bin` (set `JUCELOADER_BIN` to choose another folder) and warns if that folder is not on your `PATH`. Updating is a `git pull`; the link keeps pointing at the checkout. The clone does not need JuceKit's submodules. Install from a clone of its own, not from the JuceKit inside a project: one `run-plugin` serves every project, so `install.sh` refuses a checkout that is a project's submodule.

## Getting started

1. **Configure the project with CMake** as you normally do, for example by opening it in CLion or with `cmake -B cmake-build-debug`. `run-plugin` builds into the build folder that already exists. It never creates one.
2. **Set the project up**, from inside its folder:

   ```bash
   run-plugin init --set ~/Music/"My Plugin Dev.als"
   ```

   Name any saved Live set. `run-plugin` puts the plugin in it when it is missing. Without `--set` a run opens a new empty session, which has nowhere to put the plugin for you, so a dev set is worth having. `init` prints the plan a plain run would follow.
3. **Run it:**

   ```bash
   run-plugin
   ```

   Live quits (its save dialog is answered with Don't Save), the plugin builds, the dev set is made to agree with the build, and Live reopens with the new build loaded. `run-plugin` then reads Live's own log and prints that the plugin was restored with the build's class id, or exits with an error if Live could not load it.

## Commands

| Command | Does |
|---|---|
| `run-plugin` | Build this project's VST3 and open it in its usual DAW |
| `run-plugin au` | The same, as an Audio Unit |
| `run-plugin standalone` | Build the standalone app and open it |
| `run-plugin tool [project] [-- ARGS]` | Build the project's own application (not a plugin) and open it; `run-plugin init` stores which one and its arguments |
| `run-plugin ableton kitcat vst3` | A named project, from any folder |
| `run-plugin release` | Use the release build folder instead of debug |
| `run-plugin --no-build` | Open what is already built |
| `run-plugin show` | Print the plan a run would follow, and why, without doing anything |
| `run-plugin test [scenario.json]` | Run, then play the plugin in Live, record what it does and check it against a scenario |
| `run-plugin init` | Set up the project in the current folder |
| `run-plugin set FILE` | Choose the dev set (`none` goes back to an empty session) |
| `run-plugin quit [daw]` | Close the DAW (any edition or version), discarding unsaved changes in the open session, without building anything |
| `run-plugin quit standalone [project]` | Close the project's standalone app |
| `run-plugin help [topic]` | The overview, or one topic: `run`, `deduce`, `init`, `set`, `show`, `test`, `quit`, `tool`, `standalone`, `daws`, `files` |

The words of a run may come in any order and any case, because a project name, a DAW name and a format name can never be mistaken for one another. A project is named by its folder, ignoring case, spaces, dashes and underscores, so `kitcat` finds `Kit-Cat`. A project can be named from another folder once `run-plugin init` has been run inside it.

| Kind | Words |
|---|---|
| DAW | `ableton` or `live`, `logic` or `logicpro`, `reaper` |
| Format | `vst3` or `vst`, `au` or `component`, `standalone` or `app` |
| Build | `debug` (the default), `release` |

## How a run decides

Anything you type wins. After that come the project's settings from `init`, then what `run-plugin` finds on disk.

- **Project:** the git repository the current folder is in. From inside a submodule this is the outer project.
- **Build folder:** the first of `cmake-build-debug`, `cmake-build-release`, any other `cmake-build-*`, then `build` that holds a `CMakeCache.txt`.
- **Plugin:** read from what JUCE built, not from the folder name. JUCE puts each plugin's output in `<Target>_artefacts`. That folder's name is the CMake target, so a repository called `Kit-Cat` whose target is `KitCat` builds `KitCat_VST3`, and the file inside it is the plugin's name as the DAW shows it. Before anything has been built, the targets CMake lists are used instead.
- **Format:** VST3 if the project builds it. Otherwise its only plugin format. Standalone only when that is all the project builds.
- **DAW:** the DAW you have launched this project with most often. Otherwise the DAW whose session file the dev set is (`.als` is Ableton Live, `.logicx` Logic Pro, `.rpp` REAPER). Otherwise the only supported DAW installed.

`run-plugin show` prints each of these with the reason it was chosen.

## The dev set

A dev set is the session you test the plugin in. `run-plugin` opens it instead of an empty session. The editing described here is done for Ableton Live sets and VST3 only. A Logic Pro or REAPER session, or an Audio Unit, is opened as it is, so the plugin has to be in it already.

- **Every instance already in the set reloads.** The DAW is restarted, so each copy of the plugin in the set loads the new build.
- **The set is made to agree with the build.** A VST3 device is identified by a class ID built from the plugin's manufacturer code and plugin code (`PLUGIN_MANUFACTURER_CODE` and `PLUGIN_CODE` in `juce_add_plugin`). `run-plugin` reads both codes from the build folder (`compile_commands.json`, `build.ninja` or `flags.make`) and compares them with the ones the set was saved with. If you changed either code, the saved device would no longer load, so `run-plugin` rewrites the saved identity of every instance of the plugin to the build's codes. Its state, parameters and position in the set are untouched. If the set holds no instance of the plugin at all, `run-plugin` adds one to the first MIDI track. The edit happens while Live is closed, and a copy of the set is first kept in `~/.local/state/juceloader/backups/`.
- **Audio Units are matched by name.** How Live saves an Audio Unit's identity is not known to `run-plugin`, so it does not edit a set for an Audio Unit. If the set holds none, it opens the set and says so.
- **If the build folder records no codes**, instances are matched by name alone and nothing is edited.

## Testing in Live

`run-plugin` tells you the plugin loaded. `run-plugin test` goes on to play it in Ableton Live and check what it did there, so you test the plugin the way a DAW hosts it: through the VST3 wrapper, at Live's block sizes, following Live's transport and tempo, restored from a saved set, and with its MIDI routed to other tracks.

```bash
run-plugin test                      # play for 4 seconds, report what happened
run-plugin test cases/two-notes.json # check the result against a scenario
run-plugin test --seconds 10 --save-state cases/graph.state
```

A test does what a run does, then:

1. **Finds the plugin's test port**, if the plugin has one (see [A test port in your plugin](#a-test-port-in-your-plugin)), and loads the scenario's saved state through it.
2. **Records MIDI** from the plugin's own MIDI output port, and from the probe port when one is set.
3. **Plays.** It starts Live's transport, asks the plugin for its status one second in, plays for the scenario's length and stops.
4. **Takes a screenshot** of the plugin's editor window, if one is open in Live.
5. **Checks for trouble:** Live must still be running, with no new crash report and no error naming the plugin in its log.
6. **Compares** the notes played, the notes the probe received and the plugin's status with the scenario, prints each failure and exits with status 1 if there is any.

The report (`report.json`) and the screenshot (`plugin.png`) go to `~/.local/state/juceloader/tests/<project>/<time>/`.

### Scenarios

A scenario is a JSON file. Every key is optional; an empty file only checks that nothing crashed.

```json
{
  "seconds": 2.5,
  "state": "graph.state",
  "screenshot": true,
  "expect": {
    "notes": [60, 62],
    "routed_notes": [60],
    "status": {"playing": true, "wrapper": "VST3"}
  }
}
```

| Key | Means |
|---|---|
| `seconds` | How long to play (4 by default; `--seconds` on the command line wins) |
| `state` | A plugin state to load before playing, relative to the scenario's folder. `--save-state FILE` writes the state the plugin is in after a test, so you can set a graph up by hand once and test it from then on |
| `screenshot` | Whether to capture the plugin's window (true by default) |
| `expect.notes` | The first notes the plugin must play, in order |
| `expect.routed_notes` | The first notes the probe port must receive, in order |
| `expect.status` | Values the plugin's status must have; any key the status reports can be checked |

### Starting Live's transport

Live has no command for play, and JuceLoader installs nothing in Live. There are two ways it starts playback:

- **The space bar (the default).** `run-plugin test` brings Live to the front and presses space through System Events. It needs nothing set up, but it takes the keyboard focus for a moment, and the press goes to whichever Live window has focus.
- **A mapped play note (recommended).** Map Live's Play and Stop buttons to MIDI notes once, and `run-plugin test` sends those notes instead, without touching the keyboard:
  1. In Audio MIDI Setup, open the IAC Driver and tick *Device is online*. Add a second bus if you also want a probe (below).
  2. In Live's Settings, *Link, Tempo & MIDI*, turn **Remote** on for the IAC bus's input. Leave **Track** off for it, so the notes do not also reach your tracks.
  3. Open the dev set, enter MIDI Map mode (Cmd-M), click Play and send the note, click Stop and send another, leave MIDI Map mode, and save the set.
  4. Tell JuceLoader: `run-plugin init --play-note 36 --stop-note 37 --remote-port "IAC Driver Bus 1"`.

### Checking MIDI routed to another track

The plugin's own output port shows what the plugin played, not whether Live passed it on. To check that, add a **probe track** to the dev set: a MIDI track whose *MIDI From* is the plugin's track, monitoring set to *In*, and *MIDI To* an IAC bus (turn **Track** on for that bus's output in Live's settings). Save the set, then `run-plugin init --probe-port "IAC Driver Bus 2"`. A test records that bus too, and `expect.routed_notes` checks it. If the probe uses the same bus as the play note, the play and stop notes are left out of what it received.

### The plugin's MIDI output

The notes a test records come from a MIDI source named after the plugin, which a plugin can create with `juce::MidiOutput::createNewDevice` and fill with a copy of each block's MIDI. If yours uses another name, `run-plugin init --output-port NAME` names it. Without such a source the test still runs, but records no notes.

### A test port in your plugin

The plugin's status, and loading or saving its state, need the plugin to answer. A debug build can open a **test port**: a TCP port on `127.0.0.1` that it names in a file `~/.local/state/juceloader/ports/<plugin>-<pid>-<n>.json` holding `{"plugin": "<name>", "pid": <process id>, "port": <port>}`, deleted when the plugin closes. Each request and reply is one JSON object framed as JUCE's `InterprocessConnection` frames a message (a little-endian `0xf2b49e2c`, then the body's length, then the body), so a `juce::InterprocessConnectionServer` with default settings speaks it. Every reply carries `"ok": true`, or `"ok": false` and an `"error"`.

| Request | Reply |
|---|---|
| `{"command": "status"}` | Anything the plugin wants checked. SequenceTree answers `plugin`, `host`, `wrapper`, `sampleRate`, `blockSize`, `lastBlockSize`, `blocks`, `playing` and `bpm` |
| `{"command": "getState"}` | `{"state": "<base64>"}`: what `getStateInformation` writes |
| `{"command": "setState", "state": "<base64>"}` | Loads it with `setStateInformation` |

This is the one part of testing that lives in the plugin. A plugin without a test port is still built, loaded, played, recorded and checked for crashes; only the status and state checks are skipped.

## Ableton Live

Nothing is installed in Live, and a plain run needs nothing set up there (for testing, see [Starting Live's transport](#starting-lives-transport)). Live has no command-line way to load a plugin, so JuceLoader edits the dev set file itself while Live is closed, and then opens it.

Live is found by its app id, so any edition in any folder works, and the newest version installed is used. Before each build Live is asked to quit, and `run-plugin` answers its save dialog with Don't Save, so unsaved changes in the open set are discarded: a dev set is meant to be a fresh start each run. The click, or the keystroke when no button can be found, needs your terminal to be allowed under System Settings, Privacy & Security, Accessibility and Automation; without that, the dialog is left for you to answer. If Live does not close, nothing is built, so the open Live never runs with its plugin replaced underneath it.

## Files

Nothing is written inside a project.

| What | Where |
|---|---|
| Project settings | `~/.config/juceloader/projects/<project>.ini` |
| Launch record (the source of each project's usual DAW) | `~/.local/state/juceloader/launches.tsv` |
| Copies of a dev set, kept before a run changes it | `~/.local/state/juceloader/backups/` |
| Test port files of running plugin instances | `~/.local/state/juceloader/ports/` |
| Each test's report and screenshot | `~/.local/state/juceloader/tests/<project>/<time>/` |
| The MIDI and window helper, compiled on first use | `~/.local/state/juceloader/bin/` |

`JUCELOADER_CONFIG_HOME` and `JUCELOADER_STATE_HOME` move the first two, and `XDG_CONFIG_HOME` and `XDG_STATE_HOME` are honoured. `JUCELOADER_ABLETON_APP`, `JUCELOADER_LOGIC_APP` and `JUCELOADER_REAPER_APP` pick a particular copy of each DAW, `JUCELOADER_ABLETON_PREFERENCES` the folder holding Live's per-version `Log.txt` files, and `JUCELOADER_CRASH_REPORTS` the folder macOS writes crash reports to.

## Limitations

- **macOS only.** Finding apps, quitting them and the Audio Unit cache are all macOS mechanisms.
- **Ableton Live is the only DAW whose sessions are edited.** Logic Pro and REAPER are found, quit and opened, but their projects are not read or edited, so the plugin has to be in the project already. Only Live has been run against the real application. The DAW side is one adapter per DAW; [Adding a DAW](documentation/Adapters.md) describes what one implements.
- **Testing is Ableton Live only.** Logic Pro and REAPER have no way yet to start their transport. Testing also needs the Xcode command line tools, because Python cannot reach MIDI ports or windows itself: `swiftc` compiles a small helper (`juceloader/native/jlhelper.swift`) the first time.
- **The project must install its own plugin.** `run-plugin` builds the target and relies on JUCE's `COPY_PLUGIN_AFTER_BUILD TRUE` to put the plugin where the DAW looks. It warns when the installed copy is older than the one it just built.

## Running the tests

```bash
cd Launcher
python3 -m unittest discover -s tests
```

To check against the real Ableton Live, run this from a set-up project whose plugin is built and installed:

```bash
python3 /path/to/JuceKit/Launcher/tests/e2e/live_smoke.py
```

It copies the dev set twice into a temporary folder, once with the plugin saved under other codes and once with the plugin removed. Each copy is opened through `run-plugin --no-build`, and Live's own `Log.txt` must show the plugin restored with the class id the build is configured with. Your dev set, settings and launch record are not touched. Live is closed after each case. If Live is open when the check starts it is closed first, and unsaved changes in it are discarded.

The unit tests also run on every push that changes `Launcher/`, through GitHub Actions (`.github/workflows/launcher.yml`, macOS, Python 3.9 and 3.13). Live cannot run there, so the check above stays on your machine. To run the unit tests before each push, and the Live check as well when a project is named, run this from the JuceKit folder:

```bash
git config core.hooksPath Launcher/scripts
export JUCELOADER_SMOKE_PROJECT=~/path/to/a/project   # optional: adds the Live check
```

## License

MIT. See [LICENSE](LICENSE).
