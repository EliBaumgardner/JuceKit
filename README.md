<div align="center">

# JuceKit

**Plugin parts, build tools and a plugin launcher for JUCE developers.**

[JUCE](https://juce.com) is a C++ framework for writing audio plugins and desktop apps. JuceKit adds three things to it: a module of ready-made parts for plugins, CMake tools for projects written as C++20 modules, and a terminal command that builds your plugin and opens it in Ableton Live. The module needs the CMake tools. The tools and the command each work alone.

[![tools](https://github.com/EliBaumgardner/JuceKit/actions/workflows/tools.yml/badge.svg)](https://github.com/EliBaumgardner/JuceKit/actions/workflows/tools.yml)

[What it is](#what-it-is) · [Getting started](#getting-started) · [Folders](#folders) · [Modules](Documentation/Modules.md) · [KitUI guide](Documentation/KitUI.md) · [Build tools guide](Documentation/Tools.md) · [JuceLoader guide](Launcher/README.md)

</div>

---

## What it is

### JuceKit.Core: parts for plugins

`JuceKit.Core` is one C++20 module with two namespaces. `KitUI` is for the window, and `JuceKit` is for the processor, which works without a window.

**`KitUI`** is a library of components to build a plugin's or app's window from: buttons, bars, menus, dialogs, value editors, a code editor, a terminal, a piano keyboard, and a canvas of nodes joined by arrows. They all share one visual style, with fonts and icons included, so an interface built from them looks consistent without drawing each control yourself.

**`JuceKit`** holds the parts most plugins write again: queues and snapshots that pass data to and from the audio thread without locks, background jobs that report only the newest result, patch files with a recent list and an unsaved-changes flag, saving the state from any thread, undoable edits, and a local test port for checking a plugin inside a host.

### The build tools: C++20 modules with CMake

C++20 modules replace header files: one file declares what it offers with `export module`, and others use it with `import` instead of `#include`. CMake can build them, but normally you list every module file in `CMakeLists.txt`. With these tools you list each module's folder once, in a file called `JuceKit.json`. After that, a new file in one of those folders is built without editing CMake.

### JuceLoader: build a plugin and open it in Ableton Live

To try a change to a plugin in a DAW (the music software that hosts it), you normally close the DAW, build, reopen the DAW, find your test session and check that the new version loaded. JuceLoader does all of that with one terminal command, `run-plugin`, which you type inside your plugin's project folder:

1. It closes Ableton Live.
2. It builds your plugin with CMake.
3. It reopens Live with your test session, and adds the plugin to a MIDI track if the session does not have it yet (VST3 only).
4. It reads Live's log and tells you in the terminal whether the plugin loaded.

It can also open your plugin's standalone app instead of Live. JuceLoader runs on macOS only. You install it once on your computer, and it works with any JUCE project built with CMake, even one that uses nothing else from JuceKit.

### Projects that use it

[SequenceTree](https://github.com/EliBaumgardner/SequenceTree), a MIDI sequencer, and [Kit-Cat](https://github.com/EliBaumgardner/Kit-Cat), an instrument that rebuilds live sound from your samples, are both built with `JuceKit.Core` and the build tools.

## Getting started

`JuceKit.Core` and the build tools are added to your project. JuceLoader is installed on your computer instead, so if it is all you want, go straight to [JuceLoader](#juceloader).

For either of them, add JuceKit to your project's Git repository as a submodule. The second command also downloads JUCE, which JuceKit includes:

```bash
git submodule add https://github.com/EliBaumgardner/JuceKit.git External/JuceKit
git submodule update --init --recursive
```

### The build tools

Needs CMake 3.28 or later, Ninja, and Clang 23 or later (Homebrew's LLVM on macOS) or Visual Studio 2022 17.6 or later. The first command sets the project up: it writes `JuceKit.json`, which lists your modules, and the CMake files that build them.

```bash
cmake -P External/JuceKit/Tools/Init.cmake
cmake --preset debug
cmake --build --preset debug
```

### A plugin with JuceKit.Core

Needs Clang, because the module imports JUCE as a header unit, which only Clang builds here. Add `JuceKit.Core` to the modules in `JuceKit.json`, and to the `"uses"` of each module that imports it. It has no folder, because it is JuceKit's own:

```json
{
  "modules": {
    "JuceKit.Core": { "privateUses": ["MyPluginPluginDefinitions"] },
    "MyPlugin.Editor": { "folder": "Source/Editor", "uses": ["JuceKit.Core"], "privateUses": ["MyPluginPluginDefinitions"] }
  }
}
```

Then add JUCE and the plugin to `CMakeLists.txt`:

```cmake
add_subdirectory(External/JuceKit/External/JUCE)
include(External/JuceKit/Tools/JuceKit.cmake)

jucekit_plugin(MyPlugin PRODUCT_NAME "My Plugin" FORMATS AU VST3 Standalone)

function(my_module target)
    jucekit_plugin_module(${target})
endfunction()

jucekit_project(SETUP my_module)
jucekit_link_plugin(MyPlugin MODULES MyPluginEditor JuceKitCore JUCE juce::juce_audio_utils juce::juce_gui_extra)
```

A file then takes the module with `import JuceKit.Core;` and JUCE with `import "JuceKit/JuceInterface.h";`, or `"JuceKit/JuceProcessor.h"` in the processor. The [build tools guide](Documentation/Tools.md) explains each function and has the [compiler install commands](Documentation/Tools.md#what-you-need) for macOS, Linux and Windows.

### JuceKit on its own

To work on JuceKit itself, clone it and open its folder in your IDE, or build it from the terminal. This compiles `JuceKit.Core` without a plugin, and needs the same tools as a plugin does:

```bash
git submodule update --init
cmake -S . -B cmake-build-debug -G Ninja
cmake --build cmake-build-debug
```

A project that uses `JuceKit.Core` builds the module's tests into its own test programs. JuceKit builds and runs them itself when it is given a Catch2 checkout, `-DJUCEKIT_CATCH2=<folder>`; [Testing JuceKit.Core](Documentation/Tools.md#testing-jucekitcore) has the commands.

### JuceLoader

Needs macOS, Python 3.9 or later, CMake, and a JUCE plugin project that is built with CMake and kept in a Git repository. To open the plugin in a DAW, the project's `juce_add_plugin` call must set `COPY_PLUGIN_AFTER_BUILD TRUE`, so that each build is installed where the DAW looks for plugins.

1. Install the `run-plugin` command. Clone JuceKit into a folder of its own, outside your project:

   ```bash
   git clone https://github.com/EliBaumgardner/JuceKit.git
   ./JuceKit/Launcher/install.sh
   ```

   This puts `run-plugin` in `~/.local/bin`. If the installer warns that this folder is not on your `PATH`, add it, so your terminal can find the command.

2. Set up your plugin's project, once. `cmake -B build` creates the build folder; skip it if you already have one. `run-plugin init` tells JuceLoader which Live session to test in. Replace the paths with your own:

   ```bash
   cd ~/path/to/MyPlugin
   cmake -B build
   run-plugin init --set ~/Music/"My Test Session.als"
   ```

   Any saved Live session works. If you leave out `--set`, Live opens an empty session and you add the plugin yourself.

3. Build the plugin and open it in Live. Run this again after every change to your code:

   ```bash
   run-plugin
   ```

**Save your work in Live first.** `run-plugin` closes Live without saving, so unsaved changes in the open session are lost. To answer Live's save dialog for you, your terminal needs permission in System Settings, under Privacy & Security, in both Accessibility and Automation.

To open the standalone app instead, use `run-plugin standalone`. `run-plugin help` lists the other commands, and the [JuceLoader guide][launcher] explains them, along with what works in Logic Pro and REAPER.

## Folders

| Folder | What it holds |
|---|---|
| `Core/` | the module `JuceKit.Core`, with KitUI's fonts and icons in `Core/Resources/` |
| `Tools/` | the build tools, the optional checks on your source code written in Python, and the tools' own tests |
| `Launcher/` | JuceLoader: the `run-plugin` command, its installer, guide and tests |
| `Tests/` | the tests of `JuceKit.Core`, which a project that uses it builds into a test program of its own and JuceKit builds into `JuceKit_Tests` |
| `Documentation/` | what the module holds, and the guides to KitUI and the build tools |
| `External/JUCE` | JUCE, as a Git submodule |
| `External/libvterm` | libvterm, the terminal emulator behind KitUI's terminal component |

## Documentation

- The [module page][modules] says what `JuceKit.Core` is for, how a project uses it and how to add a part to it.
- The [KitUI guide][kitui] lists every component, and gives the rules for using the library.
- The [build tools guide][tools] covers setting up a project, `JuceKit.json`, writing module files, using JUCE and KitUI from modules, and the source checks.
- The [JuceLoader guide][launcher] covers every `run-plugin` command, how it chooses what to build and open, and automated testing of a plugin in Live.

## License

JuceKit's own source is available under the [MIT license](LICENSE). The parts it carries keep their own licenses: [JUCE](https://juce.com), [libvterm](External/libvterm/LICENSE) and the [Geist fonts](Core/Resources/Fonts/OFL.txt).

[modules]: Documentation/Modules.md
[kitui]: Documentation/KitUI.md
[tools]: Documentation/Tools.md
[launcher]: Launcher/README.md
