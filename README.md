<div align="center">

# JuceLoader

**Build a JUCE plugin and hear it in your DAW, with a ergonomic command.**

`run-plugin` builds a JUCE plugin project with CMake, then opens the result: the plugin in Ableton Live on your dev set or a new empty session, or the project's standalone app. It closes the DAW for you, repairs the dev set so the new build loads in it, and tells you whether Live loaded the plugin. Inside a project folder, plain `run-plugin` is usually all you type.

![Python 3.9+](https://img.shields.io/badge/Python_3.9+-1f2328?style=for-the-badge&logo=python&logoColor=white)
![macOS](https://img.shields.io/badge/macOS-1f2328?style=for-the-badge&logo=apple&logoColor=white)
![JUCE](https://img.shields.io/badge/JUCE-1f2328?style=for-the-badge&logo=juce&logoColor=white)
![Ableton Live](https://img.shields.io/badge/Ableton_Live-1f2328?style=for-the-badge)
![MIT License](https://img.shields.io/badge/MIT_License-1f2328?style=for-the-badge)

[Installing](#installing) · [Getting started](#getting-started) · [Commands](#commands) · [How a run decides](#how-a-run-decides) · [The dev set](#the-dev-set) · [Ableton Live](#ableton-live) · [Files](#files) · [Architecture](documentation/Architecture.md) · [Adding a DAW](documentation/Adapters.md)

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

It is a tool on your machine, like CMake itself. A project never refers to it: nothing is added to the project's repository, and anyone who doesn't install it builds the project exactly as before.

## Installing

**Requirements:** macOS, Python 3.9 or newer (the Xcode command line tools provide it), CMake, and a JUCE project built with CMake.

```bash
git clone https://github.com/EliBaumgardner/JuceLoader.git
cd JuceLoader
./install.sh
```

`install.sh` links `run-plugin` into `~/.local/bin` (set `JUCELOADER_BIN` to choose another folder) and warns if that folder is not on your `PATH`. Updating is a `git pull`; the link keeps pointing at the checkout.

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
| `run-plugin ableton kitcat vst3` | A named project, from any folder |
| `run-plugin release` | Use the release build folder instead of debug |
| `run-plugin --no-build` | Open what is already built |
| `run-plugin show` | Print the plan a run would follow, and why, without doing anything |
| `run-plugin init` | Set up the project in the current folder |
| `run-plugin set FILE` | Choose the dev set (`none` goes back to an empty session) |
| `run-plugin quit [daw]` | Close the DAW (any edition or version), discarding unsaved changes in the open session, without building anything |
| `run-plugin quit standalone [project]` | Close the project's standalone app |
| `run-plugin help [topic]` | The overview, or one topic: `run`, `deduce`, `init`, `set`, `show`, `quit`, `standalone`, `daws`, `files` |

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

## Ableton Live

Nothing is installed in Live and nothing needs setting up there. Live has no command-line way to load a plugin, so JuceLoader edits the dev set file itself while Live is closed, and then opens it.

Live is found by its app id, so any edition in any folder works, and the newest version installed is used. Before each build Live is asked to quit, and `run-plugin` answers its save dialog with Don't Save, so unsaved changes in the open set are discarded: a dev set is meant to be a fresh start each run. The click, or the keystroke when no button can be found, needs your terminal to be allowed under System Settings, Privacy & Security, Accessibility and Automation; without that, the dialog is left for you to answer. If Live does not close, nothing is built, so the open Live never runs with its plugin replaced underneath it.

## Files

Nothing is written inside a project.

| What | Where |
|---|---|
| Project settings | `~/.config/juceloader/projects/<project>.ini` |
| Launch record (the source of each project's usual DAW) | `~/.local/state/juceloader/launches.tsv` |
| Copies of a dev set, kept before a run changes it | `~/.local/state/juceloader/backups/` |

`JUCELOADER_CONFIG_HOME` and `JUCELOADER_STATE_HOME` move the first two, and `XDG_CONFIG_HOME` and `XDG_STATE_HOME` are honoured. `JUCELOADER_ABLETON_APP`, `JUCELOADER_LOGIC_APP` and `JUCELOADER_REAPER_APP` pick a particular copy of each DAW, and `JUCELOADER_ABLETON_PREFERENCES` the folder holding Live's per-version `Log.txt` files.

## Limitations

- **macOS only.** Finding apps, quitting them and the Audio Unit cache are all macOS mechanisms.
- **Ableton Live is the only DAW whose sessions are edited.** Logic Pro and REAPER are found, quit and opened, but their projects are not read or edited, so the plugin has to be in the project already. Only Live has been run against the real application. The DAW side is one adapter per DAW; [Adding a DAW](documentation/Adapters.md) describes what one implements.
- **The project must install its own plugin.** `run-plugin` builds the target and relies on JUCE's `COPY_PLUGIN_AFTER_BUILD TRUE` to put the plugin where the DAW looks. It warns when the installed copy is older than the one it just built.

## Running the tests

```bash
python3 -m unittest discover -s tests
```

To check against the real Ableton Live, run this from a set-up project whose plugin is built and installed:

```bash
python3 /path/to/JuceLoader/tests/e2e/live_smoke.py
```

It copies the dev set twice into a temporary folder, once with the plugin saved under other codes and once with the plugin removed. Each copy is opened through `run-plugin --no-build`, and Live's own `Log.txt` must show the plugin restored with the class id the build is configured with. Your dev set, settings and launch record are not touched. Live is closed after each case. If Live is open when the check starts it is closed first, and unsaved changes in it are discarded.

The unit tests also run on every push through GitHub Actions (`.github/workflows/test.yml`, macOS, Python 3.9 and 3.13). Live cannot run there, so the check above stays on your machine. To run the unit tests before each push, and the Live check as well when a project is named:

```bash
git config core.hooksPath scripts
export JUCELOADER_SMOKE_PROJECT=~/path/to/a/project   # optional: adds the Live check
```

## License

MIT. See [LICENSE](LICENSE).
