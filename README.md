<div align="center">

# JuceLoader

**Build a JUCE plugin and hear it in your DAW, with a ergonomic command.**

`run-plugin` builds a JUCE plugin project with CMake, then opens the result: the plugin in Ableton Live on your dev set or a new empty session, or the project's standalone app. Inside a project folder, plain `run-plugin` is usually all you type.

![Python 3.9+](https://img.shields.io/badge/Python_3.9+-1f2328?style=for-the-badge&logo=python&logoColor=white)
![macOS](https://img.shields.io/badge/macOS-1f2328?style=for-the-badge&logo=apple&logoColor=white)
![JUCE](https://img.shields.io/badge/JUCE-1f2328?style=for-the-badge&logo=juce&logoColor=white)
![Ableton Live](https://img.shields.io/badge/Ableton_Live-1f2328?style=for-the-badge)
![MIT License](https://img.shields.io/badge/MIT_License-1f2328?style=for-the-badge)

[Installing](#installing) · [Getting started](#getting-started) · [Commands](#commands) · [How a run decides](#how-a-run-decides) · [The dev set](#the-dev-set) · [Ableton Live](#ableton-live) · [Files](#files) · [Architecture](documentation/Architecture.md) · [Adding a DAW](documentation/Adapters.md)

</div>

---

## What it is

Testing a plugin in a DAW means the same steps every time: close the DAW so it lets go of the old plugin, build, wait for the build to install, reopen the DAW, find your test session, and put the plugin on a track if it isn't there yet. `run-plugin` does all of these steps in order.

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

   `--set` is optional. Without it, every run opens a new empty session. `init` prints the plan a plain run would follow and installs Live's one-time integration (see [Ableton Live](#ableton-live)).
3. **Run it:**

   ```bash
   run-plugin
   ```

   Live quits (answer its save dialog), the plugin builds, and Live reopens with the new build loaded.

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
| `run-plugin help [topic]` | The overview, or one topic: `run`, `deduce`, `init`, `set`, `show`, `standalone`, `daws`, `files` |

The words of a run may come in any order and any case, because a project name, a DAW name and a format name can never be mistaken for one another. A project is named by its folder, ignoring case, spaces, dashes and underscores, so `kitcat` finds `Kit-Cat`. A project can be named from another folder once `run-plugin init` has been run inside it.

| Kind | Words |
|---|---|
| DAW | `ableton`, `live` |
| Format | `vst3` or `vst`, `au` or `component`, `standalone` or `app` |
| Build | `debug` (the default), `release` |

## How a run decides

Anything you type wins. After that come the project's settings from `init`, then what `run-plugin` finds on disk.

- **Project:** the git repository the current folder is in. From inside a submodule this is the outer project.
- **Build folder:** the first of `cmake-build-debug`, `cmake-build-release`, any other `cmake-build-*`, then `build` that holds a `CMakeCache.txt`.
- **Plugin:** read from what JUCE built, not from the folder name. JUCE puts each plugin's output in `<Target>_artefacts`. That folder's name is the CMake target, so a repository called `Kit-Cat` whose target is `KitCat` builds `KitCat_VST3`, and the file inside it is the plugin's name as the DAW shows it. Before anything has been built, the targets CMake lists are used instead.
- **Format:** VST3 if the project builds it. Otherwise its only plugin format. Standalone only when that is all the project builds.
- **DAW:** the DAW you have launched this project with most often. Otherwise the DAW whose session file the dev set is (a `.als` file is Ableton Live). Otherwise the only supported DAW installed.

`run-plugin show` prints each of these with the reason it was chosen.

## The dev set

A dev set is the session you test the plugin in. `run-plugin` opens it instead of an empty session.

- **Every instance already in the set reloads.** Live is restarted, so each copy of the plugin in the set loads the new build, in whichever format it was saved with.
- **A missing format gets its own track.** Before opening the set, `run-plugin` reads it to see which formats of the plugin it holds. If the format you asked for isn't one of them, it adds a MIDI track with the plugin in that format. For example, with a set that holds a VST3 instance, `run-plugin` reopens it unchanged and `run-plugin au` adds an Audio Unit track.
- **Saving keeps the track.** The new track stays in the set only if you save when Live next asks. Once it is saved, later runs find it and add nothing.

## Ableton Live

Live has no command-line way to load a plugin, so JuceLoader includes a small control-surface script that runs inside Live. When a run needs a track added, it leaves a request; the script reads it once the set has loaded, finds the plugin in Live's browser, adds a MIDI track, loads the plugin on it, and replies.

The script is installed into Live's User Library by `run-plugin init`, or by the first run if `init` was skipped, and every run checks that it is current. Turning it on is a one-time step in Live:

1. Open **Settings > Link, Tempo & MIDI**.
2. In a free **Control Surface** slot, choose **JuceLoader**, with **Input** and **Output** set to **None**.
3. Restart Live.

A run that installs the script for the first time opens Live, prints these steps and stops, since Live can't answer until the script is on. Every run after that adds tracks on its own.

Live is found by its app id, so any edition in any folder works, and the newest version installed is used. Its quit dialog still asks about the open set before each build. If you cancel it, nothing is built, so the open Live never runs with its plugin replaced underneath it.

## Files

Nothing is written inside a project.

| What | Where |
|---|---|
| Project settings | `~/.config/juceloader/projects/<project>.ini` |
| Launch record (the source of each project's usual DAW) | `~/.local/state/juceloader/launches.tsv` |
| Live's requests and replies | `~/Library/Application Support/JuceLoader/ableton/` |

`JUCELOADER_CONFIG_HOME` and `JUCELOADER_STATE_HOME` move the first two, and `XDG_CONFIG_HOME` and `XDG_STATE_HOME` are honoured. `JUCELOADER_ABLETON_APP` picks a particular Live, and `JUCELOADER_ABLETON_USER_LIBRARY` points at a User Library that isn't in `~/Music/Ableton`.

## Limitations

- **macOS only.** Finding apps, quitting them and the Audio Unit cache are all macOS mechanisms.
- **Ableton Live is the only DAW so far.** The DAW side is one adapter per DAW; [Adding a DAW](documentation/Adapters.md) describes what one implements.
- **The project must install its own plugin.** `run-plugin` builds the target and relies on JUCE's `COPY_PLUGIN_AFTER_BUILD TRUE` to put the plugin where the DAW looks. It warns when the installed copy is older than the one it just built.
- **Plugins are found in Live's browser by name.** A plugin whose name Live shows differently from its JUCE product name needs `plugin_name` set in its settings file.

## Running the tests

```bash
python3 -m unittest discover -s tests
```

## License

MIT. See [LICENSE](LICENSE).
