<div align="center">

# JuceKit

**Reusable parts for JUCE applications and plugins.**

A library of interface components, and a set of build tools for C++ named modules. Use either one, or both.

[![tools](https://github.com/EliBaumgardner/JuceKit/actions/workflows/tools.yml/badge.svg)](https://github.com/EliBaumgardner/JuceKit/actions/workflows/tools.yml)

[What it is](#what-it-is) · [What it contains](#what-it-contains) · [Building](#building) · [KitUI guide](Documentation/KitUI.md) · [Tools guide](Documentation/Tools.md)

</div>

---

## What it is

JuceKit holds two libraries that share a repository but not code. A project takes the one it needs, and neither needs the other.

- **KitUI** is a library of [JUCE](https://juce.com) components: buttons, bars, menus, dialogs, value editors, a code editor, a terminal, a piano keyboard and a node canvas, all drawn by one look-and-feel with its own fonts and icons.
- **The tools** build a C++ project written as named modules with CMake. The project lists its modules once in a file called `JuceKit.json`, and from then on adding a class means only writing its files.

[SequenceTree](https://github.com/EliBaumgardner/SequenceTree) and [Kit-Cat](https://github.com/EliBaumgardner/Kit-Cat) use both.

## What it contains

| Folder | What it holds |
|---|---|
| `UI/` | KitUI: its components, its look-and-feel, and its fonts and icons in `UI/Resources/` |
| `Tools/` | the build tools: CMake files, the compiler setup, two source checks written in Python, and the tools' own tests |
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

## Documentation

1. [KitUI guide][kitui] lists every component, says how to add KitUI to a project, and gives the rules for using it.
2. [Tools guide][tools] covers setting up a project, `JuceKit.json`, writing module files, using JUCE and KitUI from modules, and the source checks.

[kitui]: Documentation/KitUI.md
[tools]: Documentation/Tools.md
