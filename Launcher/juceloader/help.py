"""The text run-plugin help prints: an overview and one page per command."""

from typing import Optional

OVERVIEW = """\
run-plugin builds a JUCE plugin project with CMake and opens what it built: the plugin
in a DAW, on the project's dev set or a new empty session, or the project's standalone app.

usage
  run-plugin [project] [daw] [format] [debug|release] [--no-build]
  run-plugin standalone [project]
  run-plugin show [same words as a run]
  run-plugin test [same words as a run] [SCENARIO.json] [--seconds N] [--save-state FILE]
  run-plugin init [--set FILE] [--daw NAME] [--format FORMAT] [--build-dir DIR] [test settings]
  run-plugin set FILE|none [project]
  run-plugin quit [daw | standalone [project]]
  run-plugin help [topic]

Every word of a run is optional and may come in any order. Whatever is left out is
worked out from the project, so inside a project folder plain `run-plugin` is usually enough.

  run-plugin                         this project, its usual DAW, VST3
  run-plugin au                      the same, as an Audio Unit
  run-plugin standalone              build and open the standalone app
  run-plugin ableton kitcat vst3     a named project, from any folder
  run-plugin tool                    build and open the project's own application

topics
  run         what a run does, step by step
  deduce      how the project, plugin, format and DAW are worked out
  init        setting a project up
  set         choosing the dev set
  show        seeing a plan without running it
  test        playing the plugin in the DAW and checking what it did
  quit        closing a DAW or the standalone app
  tool        building and opening an application that is not a plugin
  standalone  the standalone app
  daws        the DAWs run-plugin can drive
  files       where settings and records are kept
"""

RUN = """\
run-plugin [project] [daw] [format] [debug|release] [--no-build]

A run, in order:
  1. Works out the plan (see `run-plugin help deduce`). `run-plugin show` prints it and stops.
  2. Asks the DAW to quit and answers its save dialog with Don't Save, so a session left
     open does not stop the run. If the DAW does not close, nothing is built, so it never
     runs with a plugin replaced underneath it.
  3. Builds the format's CMake target, e.g. SequenceTree_VST3. The project is expected to
     install the plugin when it builds (JUCE's COPY_PLUGIN_AFTER_BUILD); run-plugin warns
     when the installed copy is older than the one just built. After an Audio Unit build it
     also makes macOS reread its Audio Units, so the DAW does not load a cached copy.
  4. Makes the dev set agree with the build, then opens the DAW on it (or on a new empty
     session if none is set). A VST3 device is identified by the manufacturer and plugin
     codes the build is configured with. If the set holds the plugin saved under other
     codes, run-plugin rewrites them; if the set holds no instance, it adds one to the
     first MIDI track. A copy of the set is kept before either change. The set then loads
     the new build with nothing to do by hand. Without a dev set there is nothing to place
     the plugin in, so name one once with `run-plugin set FILE`.
  5. For a VST3 in Ableton Live, waits up to a minute for Live's own log to say the plugin
     was restored with the build's class id, and prints it. If Live reports it could not
     load the plugin, run-plugin exits with status 1 and says so. Ctrl-C stops waiting.

Words
  project         a project set up with `run-plugin init`, by folder name; case, spaces,
                  dashes and underscores are ignored, so kitcat finds Kit-Cat
  daw             ableton (also: live), logic (also: logicpro), reaper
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
             session file the dev set is (.als is Ableton Live, .logicx Logic Pro, .rpp REAPER); otherwise the only
             supported DAW installed. With several installed and nothing to go on, name one.
"""

INIT = """\
run-plugin init [--set FILE] [--daw NAME] [--format FORMAT] [--build-dir DIR]
                [--play-note N] [--stop-note N] [--remote-port NAME]
                [--output-port NAME] [--probe-port NAME]
                [--app TARGET] [--app-args STRING] [--app-project PROJECT]

Run inside a project. It records the project so other folders can name it, stores the
plugin target when the build folder holds exactly one, prints the plan a plain run would
follow.

  --set FILE        the dev set to open, e.g. "Kit-Cat Dev.als"
  --daw NAME        always use this DAW for this project
  --format FORMAT   the format a plain run uses, when VST3 is not wanted
  --build-dir DIR   a build folder with another name, relative to the project
  --app TARGET      the CMake target `run-plugin tool` builds and opens; stored on its own
                    when the build folder holds exactly one application
  --app-args STRING the arguments `run-plugin tool` opens it with, e.g. "--open /path/x.json"
  --app-project P   this project has no application of its own: `run-plugin tool` builds
                    and opens the one project P (already set up with init) has

The rest are for `run-plugin test` (see `run-plugin help test`):

  --play-note N       the MIDI note Live's Play button is mapped to (0-127)
  --stop-note N       the MIDI note Live's Stop button is mapped to
  --remote-port NAME  the MIDI port those notes are sent to, e.g. "IAC Driver Bus 1"
  --output-port NAME  the MIDI source the plugin's own notes come out of; the plugin's
                      name by default
  --probe-port NAME   a MIDI source a probe track in the dev set sends its MIDI to

Running init again keeps earlier settings and changes only the options given. Nothing
is written inside the project; see `run-plugin help files`.
"""

SET = """\
run-plugin set FILE|none [project]

Chooses the dev set a run opens: a session file of a supported DAW, e.g. a .als file for
Ableton Live. `none` goes back to a new empty session each run. The project is the
current one unless named.

For a VST3 in Ableton Live, every run makes the set agree with the build before opening it,
so there is nothing to restore or repair by hand. When it changes the set it first copies it
into the state folder's backups, which `run-plugin help files` locates. A Logic Pro or
REAPER session, or an Audio Unit, is opened as it is, so the plugin must already be in it.
"""

SHOW = """\
run-plugin show [same words as a run]

Prints the plan a run with those words would follow, and why each part was chosen:
project, plugin, format and build target, build folder, DAW and session. For a dev set it
also says which formats of the plugin the set already holds, warns about instances saved
under another manufacturer or plugin code than the build's, and says whether a run will
reopen the set, rewrite its plugin identity, or add the plugin to it. When the DAW's sessions
are not edited it says the plugin must be added by hand, and with no dev set it says a run
opens a new empty session. The codes come from the build folder as last configured, so after editing CMakeLists.txt a run, which builds first,
sees them and `show` does not. It builds, quits and opens nothing.
"""

QUIT = """\
run-plugin quit [daw | standalone [project]]

Closes a DAW the way a run does: it asks the DAW to quit. If the open session has unsaved
changes the DAW shows a save dialog, and run-plugin answers it with Don't Save, so unsaved
changes are discarded (dev sets are expected to be fresh each run). It clicks a Don't Save
style button (Don't Save, Discard, Delete, No) if it can see one, and otherwise types the
DAW's shortcut for it. Name a DAW (ableton, logic, reaper) to close that one, whichever
edition or version of it is running; without a name every installed DAW that is running is
closed. `quit standalone` closes the project's built standalone app instead, and takes a
project name like a run does. Nothing is built or edited. If macOS does not let run-plugin
control the DAW (System Settings, Privacy & Security, Accessibility and Automation, for your
terminal), the dialog is left for you to answer, and run-plugin waits up to five minutes for a
DAW (ten seconds for the standalone app). It exits with status 1 if the app is still open
afterwards.
"""

TOOL = """\
run-plugin tool [project] [debug|release] [--no-build] [-- ARGS...]

By default, quits a running copy of the project's application, builds it and opens it.
To protect a running session, set app_keep_open = true in the [project] section of
the application project's INI file. While the app is open, the command stops before
quitting, building or opening another copy. This also applies with --no-build.

The application is the target the project's settings name (`run-plugin init --app TARGET`);
otherwise the only application bundle in the build folder, which init stores by itself.
It is opened with the arguments the settings hold (`run-plugin init --app-args "..."`), or
with the words after `--`, which replace them for that run. The app is opened through
macOS, so give file paths in full.

  run-plugin init                            once, inside the project
  run-plugin tool                            from then on, anywhere in the project
  run-plugin tool kitcat                     a named project, from any folder
  run-plugin tool -- --open /path/b.json     other arguments for one run

In a project with no plugin, plain `run-plugin` does the same as `run-plugin tool`.

A library or design repository with no application of its own can use another project's:
  run-plugin init --app-project sequencetree
"""

STANDALONE = """\
run-plugin standalone [project] [debug|release] [--no-build]

Builds the project's standalone app, quits a copy of it that is already running (the same
quit as `run-plugin quit standalone`), and opens the new one from the build folder. If the
old copy does not close, the new build is not opened. No DAW is involved and nothing is
recorded.
"""

TEST = """\
run-plugin test [same words as a run] [SCENARIO.json] [--seconds N] [--save-state FILE]

Does everything a run does, then plays the plugin in the DAW and checks what it did.
Ableton Live only. In order:
  1. Builds, quits and reopens the DAW on the dev set, as a run does. A failed load stops
     the test.
  2. Waits up to 20 seconds for the plugin's test port: a debug build that implements one
     writes a file naming it into the state folder's ports/ (see the README). Without one
     the test goes on, but status and state are not checked.
  3. Loads the scenario's saved state into the plugin through the port, when it names one.
  4. Records MIDI from the plugin's output port and the probe port, starts Live's
     transport, asks the plugin for its status one second in, plays for the scenario's
     length (4 seconds unless --seconds, the scenario or the settings say otherwise), and
     stops the transport. Live is started with the mapped play note when one is set, and
     otherwise by bringing Live to the front and pressing the space bar.
  5. Takes a screenshot of the plugin's editor window, if one is open, and with
     --save-state FILE writes the plugin's state to FILE for a later scenario to load.
  6. Fails when Live is no longer running, wrote a crash report, logged an error naming
     the plugin, or when what was recorded does not match the scenario.

It prints the notes played, the plugin's status and each failure, writes report.json and
plugin.png to the state folder's tests/<project>/<time>/, and exits with status 1 when
anything failed.

A scenario is a JSON file; every key is optional:
  {"seconds": 2.5, "state": "graph.state", "screenshot": true,
   "expect": {"notes": [60, 62], "routed_notes": [60], "status": {"playing": true}}}
  notes          the first notes the plugin must play, in order
  routed_notes   the first notes the probe port must receive
  status         values the plugin's status must have
A relative state path is taken from the scenario's folder.

Needs once: the Xcode command line tools (swiftc builds a small MIDI and window helper on
first use), and your terminal allowed under Accessibility (the space bar) and Screen
Recording (the screenshot). For the mapped play note and the probe, see the README.
"""

DAWS = """\
Supported DAWs

  ableton   Ableton Live, VST3 and Audio Units. Found by its app id, so any edition and
            install location works; the newest version installed is used.

            Nothing is installed in Live and nothing needs setting up there. Live cannot
            be told from outside to load a plugin, so run-plugin edits the dev set file
            while Live is closed: it points the set's VST3 device at the build's codes,
            or adds the device, and then opens the set.

  logic     Logic Pro, Audio Units. Found, quit and opened; its projects (.logicx) are not
            read or edited, so the plugin is added to the project by hand.

  reaper    REAPER, VST3 and Audio Units. Found, quit and opened; its projects (.rpp) are
            not read or edited, so the plugin is added to the project by hand.

All three are found by their app id, quit with the save dialog answered, and opened with
the dev set as it is. Only Ableton Live is checked against the real application.

Adding a DAW means adding one adapter in juceloader/daws/; see the repository's
documentation/Adapters.md.
"""

FILES = """\
Where run-plugin keeps things. Nothing is written inside a project.

  settings   ~/.config/juceloader/projects/<project>.ini, one per project: plugin
             target and name, build folder, format, DAW, dev set
  launches   ~/.local/state/juceloader/launches.tsv: date, project, DAW and format of
             every DAW run, from which the usual DAW is worked out
  backups    ~/.local/state/juceloader/backups/: the copy of a dev set kept before a
             run changes it
  ports      ~/.local/state/juceloader/ports/: one file per running plugin instance whose
             test port is open
  tests      ~/.local/state/juceloader/tests/<project>/<time>/: each test's report.json
             and plugin.png
  bin        ~/.local/state/juceloader/bin/: the compiled MIDI and window helper

JUCELOADER_CONFIG_HOME and JUCELOADER_STATE_HOME move the first two (XDG_CONFIG_HOME
and XDG_STATE_HOME are honoured too). JUCELOADER_ABLETON_APP, JUCELOADER_LOGIC_APP and
JUCELOADER_REAPER_APP name the copy of each DAW to use, and JUCELOADER_ABLETON_PREFERENCES
the folder holding Live's per-version Log.txt files, and JUCELOADER_CRASH_REPORTS the
folder macOS writes crash reports to.
"""

PAGES = {
    "run": RUN,
    "deduce": DEDUCE,
    "init": INIT,
    "set": SET,
    "show": SHOW,
    "test": TEST,
    "quit": QUIT,
    "tool": TOOL,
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
