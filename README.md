# ArsNova

ArsNova is two things for a JUCE project written in C++20 named modules: ArsNovaUI, a library of UI components, and the build tooling that turns each folder of `.cppm` and `.cpp` files into a module without listing its files.

## ArsNovaUI

ArsNovaUI is a library of UI components created with the JUCE Framework for C++.

- **Theme and drawing**: `Theme` (palette and metrics) and `CustomLookAndFeel`, which draws every icon, node shape, arrow, stroke symbol, menu and scrollbar. Drawing functions take JUCE types or the plain structs in `Theme/Visuals.h`.
- **Components**: icon buttons and button panes, value sliders, context menus, item and colour selectors, a settings menu, popup windows, panel resizers, frosted or solid bars, and a zoom/pan viewport (`DynamicPort`).
- **Node canvas**: the framework behind a canvas of nodes joined by arrows. `CanvasNode` and `CanvasArrow` are the components an application derives from, `EditCanvas` is the component that shows a `CanvasDocument`'s tree of them (with its `NodeManager`, `ArrowManager`, `CanvasHitTester` and `CanvasTreeListener`), and `CanvasController` routes the mouse to `NodeGestures` and `ArrowGestures`. The application supplies the `CanvasDocument` that edits its data and the hooks that build its own node and arrow classes. `CanvasIdentifiers` names the tree keys the framework reads.
- **Editors**: `ValueEditor`, which binds to a `ValueTree` property and shows it through a `ValueFormat` (numbers, text, pitch names, Greek letters, value pairs), and `FilePage`, a code editor over a `juce::CodeDocument`.
- **Assets**: the Geist fonts and the icon SVGs, compiled in as `ArsNovaUIFonts` and `ArsNovaUIIcons`.

The library depends only on JUCE and includes nothing outside itself.

### Using it

The library is a CMake `INTERFACE` target, so its sources compile inside the project that links it, under that project's JUCE settings. Add it after JUCE:

```cmake
add_subdirectory(JUCE)
add_subdirectory(path/to/ArsNovaUI ${CMAKE_CURRENT_BINARY_DIR}/ArsNovaUI)

target_link_libraries(MyApp PRIVATE ArsNovaUI)
```

Include headers from the repository root, for example `#include <ArsNovaUI/Theme/CustomLookAndFeel.h>`.

Everything the library declares is in `namespace ArsNovaUI`. Write the name out at every use (`ArsNovaUI::Theme`, `ArsNovaUI::IconButton`) rather than `using namespace ArsNovaUI`, so it is always plain where a type comes from.

The editor (or top-level window) sets one `ArsNovaUI::CustomLookAndFeel` on itself, and every child inherits it, so `ArsNovaUI::CustomLookAndFeel::get(*this)` works in any component once it has a parent. A pop-up or window root sets it explicitly.

Saved-state keys the settings components write live in `InterfaceIdentifiers`.

## Build tooling

`CMake/` holds the build tooling. A project includes it by adding ArsNova after JUCE, which also runs `CMake/ArsNova.cmake`:

| File | What it does |
|---|---|
| `ArsNova.cmake` | the CMake functions below; its opening comment documents each argument |
| `LLVMToolchain.cmake` | a toolchain file for macOS that builds with Homebrew's LLVM, which can scan named modules, and its libc++ `std` module |
| `CheckLayers.py` | reports a dependency cycle between source folders, through module partition imports, header-unit imports and includes |
| `CheckHeaderOverviews.py` | checks that each header and module interface opens with an overview block |
| `TestLayers.py`, `TestHeaderOverviews.py` | the two checks' own tests |

The functions:

- `arsnova_standard_library(<target>)` builds `import std;` from the source the C++ library ships, named by `CMAKE_CXX_STDLIB_MODULES_JSON`.
- `arsnova_header_unit(<name> HEADER <file>)` compiles a header once as a header unit, which files import with `import "<file>";`. Unlike a named module, a header unit carries the header's macros and its internal-linkage constants, so a project can put its JUCE includes in one header and import that.
- `arsnova_module(<target> MODULE <name> DIRECTORY <dir>)` makes a static library of every `.cppm` and `.cpp` under the folder whose module line names the module, and writes a partition, `<name>:Exports`, that re-exports every exported partition. The module's primary interface is then one line, `export import :Exports;`, and adding a class is writing its two files.
- `arsnova_use_units(<target> UNITS <unit>...)` gives a target that is not a module, such as a test program, the header units its files import.
- `arsnova_checks(LAYERS <file> ROOT <dir> HEADERS <dir>...)` registers the two checks and their tests with CTest. The layers file names the folders to scan (`roots`), the library headers a folder may not include (`external`) and the declarations exported only for tests (`testOnly`).

```cmake
add_subdirectory(JUCE)
add_subdirectory(External/ArsNova ${CMAKE_CURRENT_BINARY_DIR}/ArsNova)

arsnova_standard_library(MyStandard)
arsnova_header_unit(MyJuce HEADER ${CMAKE_CURRENT_SOURCE_DIR}/Source/Libraries/Juce.h LINK MyJuceHeaders)
arsnova_module(MyCore MODULE My.Core DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/Source/Core UNITS MyJuce)
```

Header units need Clang, and Clang calls them experimental. The build has been run with Clang 23 and CMake 4.0 on macOS; Windows and `clang-cl` are not yet tested.
