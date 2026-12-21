# JuceKit

JuceKit is two libraries that are used separately. A project can take either one, or both, and neither loads anything from the other.

| Library | Folder | What it is | A project takes it with | It needs |
|---|---|---|---|---|
| KitUI | `UI/` | JUCE UI components, written as ordinary headers and sources | `add_subdirectory(<JuceKit>/UI)` after JUCE | JUCE and C++20, with any compiler JUCE supports |
| Tools | `Tools/` | CMake functions and checks that build a C++ project written in C++20 named modules: each folder becomes a module without its files being listed, and each header a file imports is built as a header unit | `cmake -P <JuceKit>/Tools/Init.cmake` once, or `include(<JuceKit>/Tools/JuceKit.cmake)` to use the functions directly | CMake 3.28 or later and Ninja; Clang 19 or later with libc++, or MSVC; Python 3.9 for the checks. JUCE is not needed |

| Folder | Holds |
|---|---|
| `UI/` | KitUI, its `CMakeLists.txt`, and in `UI/Resources/` the fonts and icons it compiles in |
| `Tools/` | the build tooling |
| `External/` | outside code KitUI builds on: JUCE, as a submodule, and libvterm, the terminal emulator the `UI/Terminal/` components use |

## KitUI

KitUI is a library of UI components created with the JUCE Framework for C++.

- **Theme and drawing**: `Theme` (palette and metrics) and `CustomLookAndFeel`, which draws every icon, node shape, arrow, stroke symbol, menu and scrollbar. Drawing functions take JUCE types or the plain structs in `Theme/Visuals.h`.
- **Components**: icon buttons and button panes, value sliders, context menus, item and colour selectors, a settings menu, popup windows, panel resizers, frosted or solid bars, and a zoom/pan viewport (`DynamicPort`).
- **Node canvas**: the framework behind a canvas of nodes joined by arrows. `CanvasNode` and `CanvasArrow` are the components an application derives from, `EditCanvas` is the component that shows a `CanvasDocument`'s tree of them (with its `NodeManager`, `ArrowManager`, `CanvasHitTester` and `CanvasTreeListener`), and `CanvasController` routes the mouse to `NodeGestures` and `ArrowGestures`. The application supplies the `CanvasDocument` that edits its data and the hooks that build its own node and arrow classes. `CanvasIdentifiers` names the tree keys the framework reads.
- **Editors**: `ValueEditor`, which binds to a `ValueTree` property and shows it through a `ValueFormat` (numbers, text, pitch names, Greek letters, value pairs), and `FilePage`, a code editor over a `juce::CodeDocument`.
- **Assets**: the Geist fonts and the icon SVGs, compiled in as `KitUIFonts` and `KitUIIcons`.

The library depends only on JUCE and includes nothing outside itself.

### Using it

The library is a CMake `INTERFACE` target, so its sources compile inside the project that links it, under that project's JUCE settings. Add it after JUCE:

```cmake
add_subdirectory(JUCE)
add_subdirectory(path/to/JuceKit/UI ${CMAKE_CURRENT_BINARY_DIR}/KitUI)

target_link_libraries(MyApp PRIVATE KitUI)
```

Include headers from the repository root, for example `#include <UI/Theme/CustomLookAndFeel.h>`.

This is all a project needs to use the components. A project built with the tooling below can import them instead, through one of its own headers that includes them (see *Working in a project*).

Everything the library declares is in `namespace KitUI`. Write the name out at every use (`KitUI::Theme`, `KitUI::IconButton`) rather than `using namespace KitUI`, so it is always plain where a type comes from.

The editor (or top-level window) sets one `KitUI::CustomLookAndFeel` on itself, and every child inherits it, so `KitUI::CustomLookAndFeel::get(*this)` works in any component once it has a parent. A pop-up or window root sets it explicitly.

Saved-state keys the settings components write live in `InterfaceIdentifiers`.

## Tools

The tools let a project write only its source files. Adding a class means writing its two files. Using another module means writing its import and listing it. Using a header means writing its import.

### Starting a project

Add JuceKit to the repository, for example as a submodule at `External/JuceKit`, then run this once in the project folder:

```sh
cmake -P External/JuceKit/Tools/Init.cmake
```

It adds only what is missing, never overwrites or deletes a file, and can be run again:

- **`JuceKit.json`**, the list of the project's modules. Every module whose primary interface (`export module My.Core;`) is already in the project is listed with its folder and the other modules it imports. A project with no module is given one, `<project>.Core` in `Source/Core`.
- **`CMakePresets.json`**, a debug and a release build with Ninja into `cmake-build-debug` and `cmake-build-release`.
- **`CMakeLists.txt`**, written whole when there is none. An existing one gets the toolchain line before `project()` and `include(.../JuceKit.cmake)` and `jucekit_project()` after it. One that already uses JuceKit is left alone, and when it declares its modules itself no `JuceKit.json` is written.

Then build:

```sh
cmake --preset debug
cmake --build --preset debug
```

Programs and tests are declared as usual after `jucekit_project()`, and link the modules they use by target name, which is the module name without its dots:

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

| Key | Means |
|---|---|
| `folder` | the folder the module's files are in (required) |
| `uses` | modules or CMake targets the module imports, which its users see too |
| `privateUses` | the same, hidden from the module's users |
| `exclude` | files of the folder that are left out of the module |

Taking a module out of the file stops building it and leaves its files as they are. Editing the file re-runs CMake at the next build. `jucekit_project(SETUP <function>)` applies a function of the project to every module (warnings, include folders, visibility) after C++23 is asked for, and `CONFIG <file>` reads another file than `JuceKit.json`. Each module links the standard library module, built as `<project>Standard`.

### Files

| File | What it does |
|---|---|
| `Tools/Init.cmake` | the setup command above |
| `Tools/JuceKit.cmake` | takes every part below at once; this is the file `Init.cmake` names |
| `Tools/Project.cmake` | `jucekit_project`, which declares the modules `JuceKit.json` lists; takes `Modules.cmake` |
| `Tools/Modules.cmake` | `jucekit_standard_library` and `jucekit_module`, to declare modules by hand; takes `HeaderUnits.cmake` |
| `Tools/HeaderUnits.cmake` | builds each header a file imports as a header unit (see *How header units are built*) |
| `Tools/Checks.cmake` | `jucekit_checks`; needs none of the other files |
| `Tools/Toolchain.cmake` | picks the compiler: Homebrew's LLVM on macOS (Apple's clang cannot scan named modules), Clang with libc++ on Linux, MSVC on Windows; it also finds Ninja when it is not on `PATH` |
| `Tools/Include/JuceKit/StandardMacros.h` | the standard library's macros (`assert`, `errno`, `INT_MAX`, `LC_ALL`), which `import std;` cannot carry |
| `Tools/CheckLayers.py` | reports a dependency cycle between source folders, a library header a folder may not use (reached directly or through a header it imports), and a use of a declaration exported only for tests |
| `Tools/CheckHeaderOverviews.py` | checks that each header and module interface opens with an overview block |
| `Tools/Tests/` | JuceKit's own tests, which JuceKit's CI runs: the two checks' tests, and `TestProject.cmake`, which sets up and builds the small project in `Tools/Tests/Project/` the way a user would |

### Using the functions directly

A project that wants the functions without `JuceKit.json`, for example to set each module up differently, includes `JuceKit.cmake` (or only `Modules.cmake`) and calls them itself. Each file's opening comment documents its functions' arguments.

1. Before `project()`, name `Tools/Toolchain.cmake` as the toolchain unless another one is given.
2. After `project()`, add the third-party libraries, then include `JuceKit.cmake`. To spare those libraries the module scan, set `CMAKE_CXX_SCAN_FOR_MODULES` to `OFF` before adding them. JuceKit still scans every file of the project that uses modules.
3. Write one setup function that applies the settings every module of the project shares: the language level, warnings, include folders and visibility. JuceKit sets what modules themselves need.
4. Build the standard library module with `jucekit_standard_library`, and link it from the lowest module.
5. Declare each module with `jucekit_module`, and link each module to the modules below it. A library can import only the modules it links, so the compiler refuses an import that runs against the direction.
6. In each module folder, write the primary interface `<Name>.cppm`: `export module My.Core;` followed by `export import :Exports;`. The build writes `:Exports` from the partitions it finds.
7. Declare programs and tests as usual (`add_executable`) and link the modules they use. Their files need no setting from JuceKit.
8. Optionally, register the checks with `jucekit_checks` and write the layers file.

```cmake
cmake_minimum_required(VERSION 3.28)

set(JUCEKIT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/External/JuceKit" CACHE PATH "JuceKit checkout")
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE ${JUCEKIT_PATH}/Tools/Toolchain.cmake)
endif()

project(My LANGUAGES CXX)

set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
add_subdirectory(External/SomeLibrary)
include(${JUCEKIT_PATH}/Tools/JuceKit.cmake)

function(my_module target)
    target_compile_features(${target} PUBLIC cxx_std_23)
    target_include_directories(${target} PUBLIC ${PROJECT_SOURCE_DIR}/Source)
endfunction()

jucekit_standard_library(MyStandard SETUP my_module)
jucekit_module(MyCore MODULE My.Core DIRECTORY Source/Core SETUP my_module)
target_link_libraries(MyCore PUBLIC MyStandard SomeLibrary)
jucekit_module(MyApp MODULE My.App DIRECTORY Source/App SETUP my_module)
target_link_libraries(MyApp PUBLIC MyCore)

add_executable(MyTests Tests/Main.cpp)
target_link_libraries(MyTests PRIVATE MyApp)

enable_testing()
add_test(NAME MyTests COMMAND MyTests)
jucekit_checks(LAYERS ${CMAKE_CURRENT_SOURCE_DIR}/CMake/layers.json HEADERS ${CMAKE_CURRENT_SOURCE_DIR}/Source)
```

A JUCE project adds JUCE before including the tools, and adds KitUI with `add_subdirectory(<JuceKit>/UI)` if it wants the components.

### Working in a project

| To | Write | CMake runs again |
|---|---|---|
| add a class | `Counter.cppm`, which opens `export module My.Core:Counter;`, and `Counter.cpp`, which opens `module My.Core;` | no: the next build finds them |
| keep a declaration to the module's own files | a partition without `export` (`module My.Core:Detail;`), which each user imports by name (`import :Detail;`) | when an existing file changes between exported and internal, or moves to another module |
| add a module | its folder and primary interface, and its entry in `JuceKit.json` (or its `jucekit_module` call) | yes, by itself at the next build when `JuceKit.json` changes |
| use another module | `import My.Core;`, and the module in `uses` in `JuceKit.json` (or `target_link_libraries` in `CMakeLists.txt`) | yes, for the link |
| use the standard library | `import std;` | no |
| use a standard macro | `import "JuceKit/StandardMacros.h";` | no |
| use a library's headers, or a project header that carries macros | a header in the project that includes them, starting with `import std;` if they reach the standard library, imported with `import "Libraries/SomeLibrary.h";` | the first time any file imports that header |
| add a test or a program file | the file, in its target's sources or a folder the target globs | as the target's sources require |

A file imports everything it uses. A module file includes no header. A plain translation unit, such as a test, puts any `#include` before its first import. A header that imports another header re-exports it (`export import "Other.h";`), because a plain import inside a header unit reaches no importer. A library's macros exist only after the import line that brings them, so `#if JUCE_MAC` above the imports never holds; a test there uses the compiler's own macro, such as `__APPLE__`.

### How header units are built

When the top-level `CMakeLists.txt` has finished, JuceKit reads every target that file defines, and the project headers those targets include, for `import "...";` lines:

- **Finding the header.** Each named header is looked up as the compiler would: first beside the importing file, then on the target's include path, which also holds `JuceKit/StandardMacros.h`. An import that names no header stops CMake and lists the file and the folders searched.
- **Building the unit.** Each header is compiled once, with the settings of its lowest importer, meaning the importing target that links no other target importing it. It finds its library's headers through what that target links.
- **Giving the unit out.** A file that imports or declares a module gets the units it reaches, plus the units of the modules its target links. Its module scan is also turned on.

Targets in folders added with `add_subdirectory` are not read, and neither are the headers in those folders.

### Checks

`jucekit_checks(LAYERS <file>)` registers `SourceLayers`, and `HEADERS <dir>...` registers `HeaderOverviews`. A project may register either check, or both, and may include `Tools/Checks.cmake` alone to use them without the rest of the tools. The layer check also runs by hand with `python3 <JuceKit>/Tools/CheckLayers.py --check --layers CMake/layers.json`.

The layers file is JSON:

```json
{
  "roots": ["Source"],
  "external": {
    "Core": { "deny": ["juce_", "UI/"] },
    "Processor": { "deny": ["juce_gui_basics/", "UI/"], "allow": ["UI/Theme/InterfaceIdentifiers.h"] }
  },
  "testOnly": { "Processor": ["EventManager"] }
}
```

- **`roots`** (the only required key) lists the folders scanned as one tree. A folder is named by its path under a root. No two folders may depend on each other, directly or through others.
- **`external`** denies a top-level folder some library headers, by prefix, and `allow` lists exceptions. A file is held to the library headers it reaches through the headers it imports. A processor file that imports a header unit which includes `juce_gui_basics` therefore fails, even though it names `juce_gui_basics` nowhere.
- **`testOnly`** lists declarations a module exports only so its tests can reach them. Any other folder that names one fails.

### Platforms

| System | Compiler | State |
|---|---|---|
| macOS | Homebrew LLVM Clang 19 or later | built and run with Clang 23, CMake 4.1 and Ninja |
| Linux | LLVM Clang 19 or later with libc++ 18.1.2 or later | written from the CMake and LLVM documentation, not yet built |
| Windows | MSVC from Visual Studio 2022 17.6 or later, in a developer prompt | written from the CMake and Microsoft documentation, not yet built. JUCE does not build with MinGW |

Clang calls header units experimental; JuceKit turns off its warning at each import. MSVC builds them with `/exportHeader` and gives them out with `/headerUnit`.
