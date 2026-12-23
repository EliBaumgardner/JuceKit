<div align="center">

# JuceKit

**Interface components, build tools and a plugin launcher for JUCE developers.**

[JUCE](https://juce.com) is a C++ framework for writing audio plugins and desktop apps. JuceKit adds three things to it: ready-made interface components, CMake tools for projects written as C++20 modules, and a terminal command that builds your plugin and opens it in Ableton Live. Each one works without the other two.

[![tools](https://github.com/EliBaumgardner/JuceKit/actions/workflows/tools.yml/badge.svg)](https://github.com/EliBaumgardner/JuceKit/actions/workflows/tools.yml)

[What it is](#what-it-is) · [Getting started](#getting-started) · [Folders](#folders) · [KitUI guide](Documentation/KitUI.md) · [Build tools guide](Documentation/Tools.md) · [JuceLoader guide](Launcher/README.md)

</div>

---

## What it is

### KitUI: interface components

KitUI is a library of components to build a plugin's or app's window from: buttons, bars, menus, dialogs, value editors, a code editor, a terminal, a piano keyboard, and a canvas of nodes joined by arrows. They all share one visual style, with fonts and icons included, so an interface built from them looks consistent without drawing each control yourself.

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

[SequenceTree](https://github.com/EliBaumgardner/SequenceTree), a MIDI sequencer, and [Kit-Cat](https://github.com/EliBaumgardner/Kit-Cat), an instrument that rebuilds live sound from your samples, are both built with KitUI and the build tools.

## Getting started

KitUI and the build tools are added to your project. JuceLoader is installed on your computer instead, so if it is all you want, go straight to [JuceLoader](#juceloader).

For KitUI or the build tools, add JuceKit to your project's Git repository as a submodule. The second command also downloads JUCE, which JuceKit includes:

```bash
git submodule add https://github.com/EliBaumgardner/JuceKit.git External/JuceKit
git submodule update --init --recursive
```

### KitUI only

Needs CMake 3.22 or later and a C++20 compiler. Add these lines to your `CMakeLists.txt`, below its `project(...)` line. `MyApp` is your app; for a plugin, use `juce_add_plugin` in place of `juce_add_gui_app`.

```cmake
add_subdirectory(External/JuceKit/External/JUCE)
add_subdirectory(External/JuceKit/UI)

juce_add_gui_app(MyApp VERSION 1.0)
target_sources(MyApp PRIVATE Source/Main.cpp)
target_link_libraries(MyApp PRIVATE KitUI)
```

```bash
cmake -B build
cmake --build build
```

### The build tools only

Needs CMake 3.28 or later, Ninja, and Clang 23 or later (Homebrew's LLVM on macOS) or Visual Studio 2022 17.6 or later. The first command sets the project up: it writes `JuceKit.json`, which lists your modules, and the CMake files that build them.

```bash
cmake -P External/JuceKit/Tools/Init.cmake
cmake --preset debug
cmake --build --preset debug
```

### Both

Run the three commands for the build tools. Then add the KitUI lines to the end of the `CMakeLists.txt` they set up, and build again:

```cmake
add_subdirectory(External/JuceKit/External/JUCE)
add_subdirectory(External/JuceKit/UI)

juce_add_gui_app(MyApp VERSION 1.0)
target_sources(MyApp PRIVATE Source/Main.cpp)
target_link_libraries(MyApp PRIVATE KitUI)
```

```bash
cmake --build --preset debug
```

To use JUCE or KitUI inside your own module files, follow one more step in the [build tools guide](Documentation/Tools.md#using-juce-or-kitui-from-modules). The same guide has the [compiler install commands](Documentation/Tools.md#what-you-need) for macOS, Linux and Windows.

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
| `UI/` | KitUI, with its fonts and icons in `UI/Resources/` |
| `Tools/` | the build tools, two optional checks on your source code written in Python, and the tools' own tests |
| `Launcher/` | JuceLoader: the `run-plugin` command, its installer, guide and tests |
| `Documentation/` | the guides to KitUI and the build tools |
| `External/JUCE` | JUCE, as a Git submodule |
| `External/libvterm` | libvterm, the terminal emulator behind KitUI's terminal component |

## Documentation

- The [KitUI guide][kitui] lists every component, shows a complete `CMakeLists.txt`, and gives the rules for using the library.
- The [build tools guide][tools] covers setting up a project, `JuceKit.json`, writing module files, using JUCE and KitUI from modules, and the source checks.
- The [JuceLoader guide][launcher] covers every `run-plugin` command, how it chooses what to build and open, and automated testing of a plugin in Live.

## License

JuceKit's own source is available under the [MIT license](LICENSE). The parts it carries keep their own licenses: [JUCE](https://juce.com), [libvterm](External/libvterm/LICENSE) and the [Geist fonts](UI/Resources/Fonts/OFL.txt).

[kitui]: Documentation/KitUI.md
[tools]: Documentation/Tools.md
[launcher]: Launcher/README.md
