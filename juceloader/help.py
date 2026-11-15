"""The text run-plugin help prints: an overview and one page per command."""

from typing import Optional

OVERVIEW = """\
run-plugin builds a JUCE plugin project with CMake and opens what it built: the plugin
in a DAW, on the project's dev set or a new empty session, or the project's standalone app.

usage
  run-plugin [project] [daw] [format] [debug|release] [--no-build]
  run-plugin standalone [project]
  run-plugin show [same words as a run]
  run-plugin init [--set FILE] [--daw NAME] [--format FORMAT] [--build-dir DIR]
  run-plugin set FILE|none [project]
  run-plugin help [topic]

Every word of a run is optional and may come in any order. Whatever is left out is
worked out from the project, so inside a project folder plain `run-plugin` is usually enough.

  run-plugin                         this project, its usual DAW, VST3
  run-plugin au                      the same, as an Audio Unit
  run-plugin standalone              build and open the standalone app
  run-plugin ableton kitcat vst3     a named project, from any folder

topics
  run         what a run does, step by step
  deduce      how the project, plugin, format and DAW are worked out
  init        setting a project up
  set         choosing the dev set
  show        seeing a plan without running it
  standalone  the standalone app
  daws        the DAWs run-plugin can drive, and the one-time setup each needs
  files       where settings and records are kept
"""

RUN = """\
run-plugin [project] [daw] [format] [debug|release] [--no-build]

A run, in order:
  1. Works out the plan (see `run-plugin help deduce`). `run-plugin show` prints it and stops.
  2. Asks the DAW to quit. Its own save dialog asks about the open session. If you cancel,
     nothing is built, so the DAW never runs with a plugin replaced underneath it.
  3. Builds the format's CMake target, e.g. SequenceTree_VST3. The project is expected to
     install the plugin when it builds (JUCE's COPY_PLUGIN_AFTER_BUILD); run-plugin warns
     when the installed copy is older than the one just built. After an Audio Unit build it
     also makes macOS reread its Audio Units, so the DAW does not load a cached copy.
  4. Opens the DAW on the project's dev set, or on a new empty session if none is set.
     Every instance of the plugin already in the dev set loads the new build, in the format
     it was saved with.
  5. If the session holds no instance in the requested format, adds a MIDI track with the
     plugin in that format. Save the set when the DAW next asks, and later runs find that
     track and add nothing.

Words
  project         a project set up with `run-plugin init`, by folder name; case, spaces,
                  dashes and underscores are ignored, so kitcat finds Kit-Cat
  daw             ableton (also: live)
  format          vst3 (also: vst), au (also: component), standalone (also: app)
  debug, release  which CMake build folder to use; debug is the default
  --no-build      open what is already built
"""

DEDUCE = """\
How a run decides what to do. Words typed on the command line always win; after them,
the project's settings from `run-plugin init`; after those, what is found on disk.

  project    the git repository the current folder is in (the outer one, from inside a
             submodule), or the project named on the command line
  build      the first folder holding a CMakeCache.txt, in this order: cmake-build-debug,
             cmake-build-release, any other cmake-build-*, build
  plugin     the <Target>_artefacts folder JUCE made in the build folder; its name gives the
             CMake target (KitCat) and the file inside gives the plugin's name (Kit-Cat).
             Before anything is built, the targets CMake lists are used instead.
  format     VST3 if the project builds it; otherwise its only plugin format; standalone
             only when it is all the project builds
  daw        the DAW this project was launched with most often; otherwise the DAW whose
             session file the dev set is (.als is Ableton Live); otherwise the only
             supported DAW installed. With several installed and nothing to go on, name one.
"""

INIT = """\
run-plugin init [--set FILE] [--daw NAME] [--format FORMAT] [--build-dir DIR]

Run inside a project. It records the project so other folders can name it, stores the
plugin target when the build folder holds exactly one, prints the plan a plain run would
follow, and installs the DAW's one-time integration if it is missing.

  --set FILE        the dev set to open, e.g. "Kit-Cat Dev.als"
  --daw NAME        always use this DAW for this project
  --format FORMAT   the format a plain run uses, when VST3 is not wanted
  --build-dir DIR   a build folder with another name, relative to the project

Running init again keeps earlier settings and changes only the options given. Nothing
is written inside the project; see `run-plugin help files`.
"""

SET = """\
run-plugin set FILE|none [project]

Chooses the dev set a run opens: a session file of a supported DAW, e.g. a .als file for
Ableton Live. `none` goes back to a new empty session each run. The project is the
current one unless named.
"""

SHOW = """\
run-plugin show [same words as a run]

Prints the plan a run with those words would follow, and why each part was chosen:
project, plugin, format and build target, build folder, DAW and session. For a dev set it
also says which formats of the plugin the set already holds, and whether a track will be
added. It builds, quits and opens nothing.
"""

STANDALONE = """\
run-plugin standalone [project] [debug|release] [--no-build]

Builds the project's standalone app, quits a copy of it that is already running, and opens
the new one from the build folder. No DAW is involved and nothing is recorded.
"""

DAWS = """\
Supported DAWs

  ableton   Ableton Live, VST3 and Audio Units. Found by its app id, so any edition and
            install location works; the newest version installed is used.

            Live cannot be told from outside to load a plugin, so run-plugin installs a
            small control-surface script into Live's User Library. Turn it on once:
            Settings > Link, Tempo & MIDI, choose JuceLoader in a free Control Surface
            slot (Input and Output: None), and restart Live. `run-plugin init` installs
            the script; every run checks that it is current.

Adding a DAW means adding one adapter in juceloader/daws/; see the repository's
documentation/Adapters.md.
"""

FILES = """\
Where run-plugin keeps things. Nothing is written inside a project.

  settings   ~/.config/juceloader/projects/<project>.ini, one per project: plugin
             target and name, build folder, format, DAW, dev set
  launches   ~/.local/state/juceloader/launches.tsv: date, project, DAW and format of
             every DAW run, from which the usual DAW is worked out
  ableton    ~/Library/Application Support/JuceLoader/ableton/: the request a run leaves
             for Live's control-surface script, and its reply

JUCELOADER_CONFIG_HOME and JUCELOADER_STATE_HOME move the first two (XDG_CONFIG_HOME
and XDG_STATE_HOME are honoured too). JUCELOADER_ABLETON_APP names a Live app to use,
and JUCELOADER_ABLETON_USER_LIBRARY a User Library in another place.
"""

PAGES = {
    "run": RUN,
    "deduce": DEDUCE,
    "init": INIT,
    "set": SET,
    "show": SHOW,
    "standalone": STANDALONE,
    "daws": DAWS,
    "files": FILES,
}

TOPICS = list(PAGES)


def text(topic: Optional[str]) -> Optional[str]:
    """The overview when topic is None, the page for a known topic, None for an unknown one."""
    if topic is None:
        return OVERVIEW
    return PAGES.get(topic.lower())
