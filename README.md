<div align="center">

# JuceKit

**Reusable parts for JUCE applications and plugins.**

A library of interface components, and a set of build tools for C++ named modules. Use either one, or both.

[![tools](https://github.com/EliBaumgardner/JuceKit/actions/workflows/tools.yml/badge.svg)](https://github.com/EliBaumgardner/JuceKit/actions/workflows/tools.yml)

[What it is](#what-it-is) · [What it contains](#what-it-contains) · [Building](#building) · [Using KitUI](#using-kitui) · [Setting up the tools](#setting-up-the-tools) · [Documentation](#documentation)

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

Clone the repository with its submodule:

```bash
git clone https://github.com/EliBaumgardner/JuceKit.git
cd JuceKit
git submodule update --init
```

### KitUI

KitUI needs CMake 3.22 or later and a C++20 compiler. Its components compile inside the project that uses it, so on its own it builds only its fonts, its icons and libvterm. This confirms that it configures and builds:

```bash
cmake -S UI -B build/KitUI
cmake --build build/KitUI
```

On Linux, install JUCE's packages first ([JUCE's Linux dependencies](https://github.com/juce-framework/JUCE/blob/master/docs/Linux%20Dependencies.md)).

### The tools

The tools need CMake 3.28 or later, Ninja and Python 3.9 or later, and a compiler that builds named modules:

| System | Compiler | How to install it |
|---|---|---|
| macOS | Homebrew's LLVM, Clang 23 or later | `brew install llvm ninja` |
| Linux | Clang 23 or later with its libc++ | from [apt.llvm.org](https://apt.llvm.org): `sudo bash llvm.sh 23`, then `sudo apt-get install clang-tools-23 libc++-23-dev libc++abi-23-dev ninja-build` |
| Windows | MSVC from Visual Studio 2022 17.6 or later | run CMake from a Visual Studio developer prompt |

The tools find the compiler and Ninja themselves. Their tests set up and build a small project the way a user would:

```bash
python3 -B Tools/Tests/TestLayers.py
python3 -B Tools/Tests/TestHeaderOverviews.py
cmake -DWORK=build/ToolsTest -P Tools/Tests/TestProject.cmake
```

## Using KitUI

Add JUCE first, then KitUI, and link it:

```cmake
add_subdirectory(JUCE)
add_subdirectory(path/to/JuceKit/UI ${CMAKE_CURRENT_BINARY_DIR}/KitUI)
target_link_libraries(MyApp PRIVATE KitUI)
```

Include its headers from the repository root (`#include <UI/Theme/CustomLookAndFeel.h>`), and set one `KitUI::CustomLookAndFeel` on the top-level window. The KitUI guide lists every component and the rules for using them.<sub>[1][kitui]</sub>

## Setting up the tools

Add JuceKit to your project, for example as a submodule at `External/JuceKit`, then run this in the project folder:

```bash
cmake -P External/JuceKit/Tools/Init.cmake
cmake --preset debug
cmake --build --preset debug
```

The first command writes what is missing and changes nothing else:

- `JuceKit.json`, listing the modules it finds in the project;
- `CMakePresets.json`, with a debug and a release build;
- the lines in `CMakeLists.txt` that load the tools.

To add a module later, add its folder to `JuceKit.json`:

```json
{
  "modules": {
    "My.Core": { "folder": "Source/Core" },
    "My.App":  { "folder": "Source/App", "uses": ["My.Core"] }
  }
}
```

The tools guide covers the rest of `JuceKit.json`, how to write module files, the source checks, and using the tools without `JuceKit.json`.<sub>[2][tools]</sub>

## Documentation

1. [KitUI guide][kitui] lists every component, says how to add KitUI to a project, and gives the rules for using it.
2. [Tools guide][tools] covers project setup, `JuceKit.json`, day-to-day work with modules, the source checks, each tools file, and the supported systems.

[kitui]: Documentation/KitUI.md
[tools]: Documentation/Tools.md
