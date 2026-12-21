# JuceKit

JuceKit holds two libraries. A project can use either one, or both; neither needs the other.

| Library | Folder | What it is | How a project adds it | Needs |
|---|---|---|---|---|
| KitUI | `UI/` | JUCE UI components | `add_subdirectory(<JuceKit>/UI)` after JUCE | JUCE, C++20 |
| Tools | `Tools/` | CMake build tools for C++20 named modules | `cmake -P <JuceKit>/Tools/Init.cmake`, once | CMake 3.28+, Ninja, Clang 23+ with libc++ or MSVC; Python 3.9 for the checks |

`External/` holds JUCE (a submodule) and libvterm, the terminal emulator `UI/Terminal/` uses.

## KitUI

- **Theme and drawing**: `Theme` (colours and sizes) and `CustomLookAndFeel`, which draws the icons, node shapes, arrows, menus and scrollbars.
- **Components**: icon buttons, sliders, context menus, selectors, a settings menu, popup windows, panel resizers, bars, and a zoom and pan viewport (`DynamicPort`).
- **Node canvas**: a canvas of nodes joined by arrows. The application derives its nodes and arrows from `CanvasNode` and `CanvasArrow` and supplies a `CanvasDocument` that edits its data; `EditCanvas` shows it, and `CanvasController` sends mouse input to `NodeGestures` and `ArrowGestures`.
- **Editors**: `ValueEditor`, which edits one `ValueTree` property in a chosen format, and `FilePage`, a code editor.
- **Assets**: the Geist fonts and the icons, compiled in as `KitUIFonts` and `KitUIIcons`.

```cmake
add_subdirectory(JUCE)
add_subdirectory(path/to/JuceKit/UI ${CMAKE_CURRENT_BINARY_DIR}/KitUI)
target_link_libraries(MyApp PRIVATE KitUI)
```

Headers are included from the repository root: `#include <UI/Theme/CustomLookAndFeel.h>`. The sources compile inside the project that links KitUI, with that project's JUCE settings.

- Everything is in `namespace KitUI`. Write the name at each use (`KitUI::Theme`), not `using namespace KitUI`.
- Set one `KitUI::CustomLookAndFeel` on the top-level window. Its children inherit it, so `KitUI::CustomLookAndFeel::get(*this)` works in any component that has a parent. A popup sets its own.
- The settings components save their values under the keys in `InterfaceIdentifiers`.

## Tools

With the tools, a project lists its modules once and then only writes source files. No list of files is kept by hand.

### Start a project

Add JuceKit to the repository (for example as a submodule at `External/JuceKit`), then run this in the project folder:

```sh
cmake -P External/JuceKit/Tools/Init.cmake
cmake --preset debug
cmake --build --preset debug
```

`Init.cmake` writes only files that are missing and never deletes anything, so it is safe to run again:

- `JuceKit.json`: the project's modules, found from the files that start with `export module <name>;`. A project with none gets `<project>.Core` in `Source/Core`.
- `CMakePresets.json`: a debug and a release build, with Ninja, into `cmake-build-debug` and `cmake-build-release`.
- `CMakeLists.txt`: written when there is none. An existing one gets the toolchain line before `project()`, and the include of `JuceKit.cmake` and `jucekit_project()` after it. One that already uses JuceKit is left alone.

Programs and tests go after `jucekit_project()` as usual. A module's target name is its name without dots (`My.App` is `MyApp`):

```cmake
add_executable(App Source/Main.cpp)
target_link_libraries(App PRIVATE MyApp)
```

### JuceKit.json

```json
{
  "modules": {
    "My.Core": { "folder": "Source/Core", "uses": ["SomeLibrary"] },
    "My.App":  { "folder": "Source/App", "uses": ["My.Core"], "privateUses": ["juce::juce_gui_basics"], "exclude": ["Source/App/Old.cpp"] }
  }
}
```

| Key | Meaning |
|---|---|
| `folder` | where the module's files are (required) |
| `uses` | modules or CMake targets the module uses; its users get them too |
| `privateUses` | the same, but its users do not get them |
| `exclude` | files in the folder that are not part of the module |

- Removing a module from the file stops building it. Its files stay.
- Editing the file makes the next build run CMake again.
- `jucekit_project(SETUP <function>)` runs a project function on every module, for settings such as warnings and include folders. `CONFIG <file>` reads a different file.

### Day-to-day work

| To | Write | Run CMake again? |
|---|---|---|
| add a class | `Counter.cppm` starting `export module My.Core:Counter;` and `Counter.cpp` starting `module My.Core;` | no |
| keep a declaration inside the module | a partition without `export` (`module My.Core:Detail;`), imported by name (`import :Detail;`) | only when a file moves between exported and internal, or to another module |
| add a module | its folder, `<Name>.cppm` containing `export module My.Core;` and `export import :Exports;`, and its entry in `JuceKit.json` | runs by itself |
| use another module | `import My.Core;`, and add it to `uses` | runs by itself |
| use the standard library | `import std;` | no |
| use a standard macro (`assert`, `INT_MAX`) | `import "JuceKit/StandardMacros.h";` | no |
| use a library's headers | a project header that includes them (starting with `import std;` if they use the standard library), imported as `import "Libraries/SomeLibrary.h";` | the first time that header is imported |

Rules for files:
- A module file includes no headers; it imports what it uses.
- A plain file, such as a test, puts its `#include` lines before its imports.
- A header that imports another header writes `export import "Other.h";`, or the files that import it will not see it.
- A library's macros exist only after the line that imports them, so `#if JUCE_MAC` above the imports is always false. Use the compiler's own macro there (`__APPLE__`).

### Files

| File | What it does |
|---|---|
| `Init.cmake` | sets up a project (above) |
| `JuceKit.cmake` | includes all of the files below |
| `Project.cmake` | `jucekit_project`: builds the modules `JuceKit.json` lists |
| `Modules.cmake` | `jucekit_standard_library` and `jucekit_module`, to declare modules by hand |
| `HeaderUnits.cmake` | builds each header that a file imports |
| `Checks.cmake` | `jucekit_checks`; works on its own |
| `Toolchain.cmake` | picks the compiler: Homebrew LLVM on macOS (Apple's clang cannot build named modules), Clang with libc++ on Linux, MSVC on Windows; finds Ninja if it is not on `PATH` |
| `Include/JuceKit/StandardMacros.h` | the standard macros, which `import std;` does not carry |
| `CheckLayers.py`, `CheckHeaderOverviews.py` | the checks |
| `Tests/` | JuceKit's own tests; CI runs them and builds `Tests/Project` from scratch with `Init.cmake` on macOS, Linux and Windows |

Each `.cmake` file explains its functions' arguments at the top.

### Without JuceKit.json

A project that wants to set up each module itself calls the functions directly:

```cmake
cmake_minimum_required(VERSION 3.28)

set(JUCEKIT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/External/JuceKit" CACHE PATH "JuceKit checkout")
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE ${JUCEKIT_PATH}/Tools/Toolchain.cmake)
endif()

project(My LANGUAGES CXX)

set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
add_subdirectory(External/SomeLibrary)
include(${JUCEKIT_PATH}/Tools/Modules.cmake)

function(my_module target)
    target_compile_features(${target} PUBLIC cxx_std_23)
endfunction()

jucekit_standard_library(MyStandard SETUP my_module)
jucekit_module(MyCore MODULE My.Core DIRECTORY Source/Core SETUP my_module)
target_link_libraries(MyCore PUBLIC MyStandard SomeLibrary)
jucekit_module(MyApp MODULE My.App DIRECTORY Source/App SETUP my_module)
target_link_libraries(MyApp PUBLIC MyCore)
```

- `CMAKE_CXX_SCAN_FOR_MODULES OFF` before outside libraries saves scanning them. JuceKit still scans the project's own module files.
- A module can import only the modules it links, so the compiler rejects an import that goes the wrong way.

### How imported headers are built

After the top-level `CMakeLists.txt` finishes, JuceKit reads the `import "...";` lines in every target it defines and builds each named header once:

- It finds the header the way the compiler does: next to the importing file first, then on the target's include path.
- It compiles the header with the settings of the lowest target that imports it, so every importer can use the result.
- It gives each module file the headers it imports, and those its linked modules import.

Targets added with `add_subdirectory`, such as JUCE's, are not read.

### Checks

```cmake
jucekit_checks(HEADERS ${CMAKE_CURRENT_SOURCE_DIR}/Source)
```

- The ctest `SourceLayers` is added when `JuceKit.json` has a `"layers"` section. It fails when two source folders depend on each other or a folder uses a library it is denied. Run it by hand with `python3 <JuceKit>/Tools/CheckLayers.py --check`.
- `HEADERS` adds `HeaderOverviews`, which fails when a header or module interface does not start with a comment that describes it.

A project can include `Tools/Checks.cmake` alone to use only the checks; its `JuceKit.json` then needs only `"layers"`.

```json
{
  "modules": { ... },
  "layers": {
    "roots": ["Source"],
    "external": {
      "Core": { "deny": ["juce_", "UI/"] },
      "Processor": { "deny": ["juce_gui_basics/", "UI/"], "allow": ["UI/Theme/InterfaceIdentifiers.h"] }
    },
    "testOnly": { "Processor": ["EventManager"] }
  }
}
```

- `roots`: the folders checked (`Source` when left out). A folder is named by its path inside a root.
- `external`: library headers a top-level folder may not use, by prefix, with `allow` for exceptions. Headers reached through an imported header count.
- `testOnly`: names a module exports only for its tests. Any other folder that uses one fails.

### Platforms

| System | Compiler | Tested in CI |
|---|---|---|
| macOS | Homebrew LLVM Clang 23 or later | macOS 15, Clang 23 |
| Linux | Clang 23 or later with its libc++, from [apt.llvm.org](https://apt.llvm.org) | Ubuntu 26.04, Clang 23 |
| Windows | MSVC from Visual Studio 2022 17.6 or later, run from a developer prompt (JUCE does not build with MinGW) | Windows Server 2025, MSVC 19.52 |

CI tests each system with CMake 4.4 and 4.5. Clang 22 and earlier refuse a library header that follows `import std;` in an imported header, so JuceKit stops with that message on them.
