<div align="center">

# JuceKit

**Reusable parts for JUCE applications and plugins.**

A library of interface components, a set of build tools for C++ named modules, and a command that builds a plugin and opens it in a DAW. Use any of them on its own.

[![tools](https://github.com/EliBaumgardner/JuceKit/actions/workflows/tools.yml/badge.svg)](https://github.com/EliBaumgardner/JuceKit/actions/workflows/tools.yml)

[What it is](#what-it-is) · [What it contains](#what-it-contains) · [Building](#building) · [KitUI guide](Documentation/KitUI.md) · [Tools guide](Documentation/Tools.md) · [Launcher guide](Launcher/README.md)

</div>

---

## What it is

JuceKit holds three parts that share a repository but not code. Take the ones you need; none needs another.

- **KitUI** is a library of [JUCE](https://juce.com) components: buttons, bars, menus, dialogs, value editors, a code editor, a terminal, a piano keyboard and a node canvas, all drawn by one look-and-feel with its own fonts and icons.
- **The tools** build a C++ project written as named modules with CMake. The project lists its modules once in a file called `JuceKit.json`, and from then on adding a class means only writing its files.
- **The launcher**, JuceLoader, is the `run-plugin` command: it builds a JUCE plugin and opens it in Ableton Live, or opens the project's standalone app. It is macOS only, is installed once on your machine, and works with any JUCE project built with CMake, whether or not the project uses JuceKit.

[SequenceTree](https://github.com/EliBaumgardner/SequenceTree) and [Kit-Cat](https://github.com/EliBaumgardner/Kit-Cat) use both libraries.

## What it contains

| Folder | What it holds |
|---|---|
| `UI/` | KitUI: its components, its look-and-feel, and its fonts and icons in `UI/Resources/` |
| `Tools/` | the build tools: CMake files, the compiler setup, two source checks written in Python, and the tools' own tests |
| `Launcher/` | JuceLoader: the `run-plugin` command, its installer, documentation and tests |
| `External/JUCE` | JUCE, as a Git submodule |
| `External/libvterm` | libvterm, the terminal emulator KitUI's terminal uses |
| `Documentation/` | the full guides to KitUI and the tools |

## Building

Add JuceKit to your project's repository:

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

### The tools only

Needs CMake 3.28 or later, Ninja, and Clang 23 or later (Homebrew's LLVM on macOS) or Visual Studio 2022 17.6 or later. The first command sets the project up: it writes `JuceKit.json`, which lists your modules, and the CMake files that build them.

```bash
cmake -P External/JuceKit/Tools/Init.cmake
cmake --preset debug
cmake --build --preset debug
```

### Both

Run the three commands for the tools. Then add the KitUI lines to the end of the `CMakeLists.txt` they set up, and build again:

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

Module files that use JUCE or KitUI need one more step, which the tools guide explains along with the install commands for each system.<sub>[2][tools]</sub> The KitUI guide shows a complete `CMakeLists.txt`.<sub>[1][kitui]</sub>

### The launcher

Needs macOS and Python 3.9 or later. Install it from a clone of its own, not from a project's submodule:

```bash
git clone https://github.com/EliBaumgardner/JuceKit.git
./JuceKit/Launcher/install.sh
```

Then run `run-plugin init` once inside your project, and `run-plugin` to build and open it.

## Documentation

1. [KitUI guide][kitui] lists every component, says how to add KitUI to a project, and gives the rules for using it.
2. [Tools guide][tools] covers setting up a project, `JuceKit.json`, writing module files, using JUCE and KitUI from modules, and the source checks.
3. [Launcher guide][launcher] covers installing `run-plugin`, its commands, the dev set and testing a plugin in Live.

## License

JuceKit's own source is available under the [MIT license](LICENSE). The parts it carries keep their own licenses: [JUCE](https://juce.com), [libvterm](External/libvterm/LICENSE) and the [Geist fonts](UI/Resources/Fonts/OFL.txt).

[kitui]: Documentation/KitUI.md
[tools]: Documentation/Tools.md
[launcher]: Launcher/README.md
