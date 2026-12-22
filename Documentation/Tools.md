# JuceKit Tools

The tools build C++ code that is written as named modules.

A named module is C++20's replacement for header files. A file starts with `export module Name;` and declares what it offers; another file uses it with `import Name;` in place of `#include`. CMake can build modules, but normally you must list every module and every one of its files in `CMakeLists.txt`. With these tools you write each module's folder once, in a file called `JuceKit.json`, and any file you add to that folder is built without touching CMake.

The tools do not need KitUI, and KitUI does not need them.

## What you need

| System | Compiler | Install |
|---|---|---|
| macOS | Clang 23 or later from Homebrew's LLVM. Apple's own clang cannot build modules. | `brew install llvm ninja` |
| Linux | Clang 23 or later with its C++ library, libc++ | `curl -fsSL https://apt.llvm.org/llvm.sh -o llvm.sh`, `sudo bash llvm.sh 23`, then `sudo apt-get install clang-tools-23 libc++-23-dev libc++abi-23-dev ninja-build` |
| Windows | MSVC from Visual Studio 2022 17.6 or later. Run CMake from the "Developer Command Prompt" that Visual Studio installs. | Visual Studio installer |

You also need CMake 3.28 or later and Ninja, the build program CMake runs. You need Python 3.9 or later only for the source checks. You do not have to point CMake at the compiler or at Ninja: the tools find both.

Each system is tested on GitHub with CMake 4.4 and 4.5: macOS 15 with Clang 23, Ubuntu 26.04 with Clang 23, and Windows Server 2025 with MSVC 19.52.

## Set up a project

1. Add JuceKit to your project's repository:

   ```sh
   git submodule add https://github.com/EliBaumgardner/JuceKit.git External/JuceKit
   ```

2. In your project's folder, run the setup script, then configure and build:

   ```sh
   cmake -P External/JuceKit/Tools/Init.cmake
   cmake --preset debug
   cmake --build --preset debug
   ```

The setup script, `Init.cmake`, writes three things. It only adds what is missing, so running it again is safe and never deletes anything.

- **`JuceKit.json`** lists your modules. The script finds each file that starts with `export module <Name>;` and records its module and folder. If it finds none, it lists one module, `<YourProject>.Core`, in `Source/Core`.
- **`CMakePresets.json`** holds two named build setups. `debug` builds into `cmake-build-debug`, and `release` builds an optimised copy into `cmake-build-release`. `cmake --preset debug` uses the first.
- **`CMakeLists.txt`**: if you have none, the script writes one. If you have one, it adds lines in two places:
  - above your `project(...)` line, lines that make CMake use the tools' compiler setup;
  - below it, `include(External/JuceKit/Tools/JuceKit.cmake)` and `jucekit_project()`, which builds every module in `JuceKit.json`.

## Add your program and tests

Each module becomes a library with the module's name minus its dots: module `My.App` becomes library `MyApp`. Those libraries exist only after the `jucekit_project()` line has run, so add your program below that line and link it to the module it uses:

```cmake
jucekit_project()

add_executable(App Source/Main.cpp)
target_link_libraries(App PRIVATE MyApp)
```

Tests are added the same way, below `jucekit_project()`.

## JuceKit.json

Each entry names a module and says where its files are and what it uses:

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
| `folder` | the folder holding the module's files. Required. |
| `uses` | other modules, or libraries your `CMakeLists.txt` defines, that the module uses. Anything that uses this module can use them too. |
| `privateUses` | the same, but only this module can use them |
| `exclude` | files in the folder that are not part of the module |

- Removing an entry stops building that module. Its files stay where they are.
- After you edit `JuceKit.json`, the next build rereads it by itself.
- `jucekit_project(SETUP <function>)` calls a function of yours on every module, for settings that all of them share, such as warning flags. `jucekit_project(CONFIG <file>)` reads a file other than `JuceKit.json`.

## Writing module files

A module can be one file or several. When it has several, each file is a part of it, called a partition, and is named `Module:Part`.

| To | Do this | Rerun CMake? |
|---|---|---|
| add a class to a module | write `Counter.cppm`, starting with `export module My.Core:Counter;`, for the declarations. Write `Counter.cpp`, starting with `module My.Core;`, for the function bodies. | no |
| hide a declaration from other modules | put it in a part without `export`, starting with `module My.Core:Detail;`, and write `import :Detail;` in the files of the module that use it | only when a file changes between hidden and offered, or moves to another module |
| add a module | make its folder. Add `<Name>.cppm` holding the two lines `export module My.Core;` and `export import :Exports;`, and add the module to `JuceKit.json`. `:Exports` is a part the tools write for you: it offers every part you mark `export`. | happens by itself |
| use another module | write `import My.Core;` and add `My.Core` to `uses` | happens by itself |
| use the standard library | write `import std;` | no |
| use a standard macro, such as `assert` or `INT_MAX` | write `import "JuceKit/StandardMacros.h";` | no |
| use another library's headers | write a header of your own that includes them, for example `Source/Libraries/SomeLibrary.h`, and write `import "Libraries/SomeLibrary.h";` where you need it. Start that header with `import std;` if the library uses the standard library. | only the first time the header is imported |

A header you `import` with quotes, like the last two rows, is called a header unit: the tools compile it once, and every file that imports it reuses the result.

Rules for files:

- A module file never writes `#include`. It imports what it uses.
- A file that is not a module, such as a test, puts its `#include` lines before its `import` lines.
- A header that imports another header must write `export import "Other.h";`. With a plain `import`, the files that import it do not see `Other.h`.
- A library's macros exist only below the line that imports them. So `#if JUCE_MAC` written above the imports is always false. Above the imports, use the compiler's own macro instead, such as `__APPLE__`.

## Using JUCE or KitUI from modules

JUCE must be compiled once, inside your app or plugin. So module files cannot link JUCE or KitUI; they only see their headers. [Kit-Cat's `CMakeLists.txt`](https://github.com/EliBaumgardner/Kit-Cat/blob/main/CMakeLists.txt) is a complete example. In short:

1. Link JUCE's modules and KitUI to the app or plugin made with `juce_add_gui_app` or `juce_add_plugin`.
2. Make a library with no files that only gives out the headers, and add it to the modules' `uses` in `JuceKit.json`:

   ```cmake
   add_library(MyLibraryHeaders INTERFACE)
   target_include_directories(MyLibraryHeaders INTERFACE
       ${JUCEKIT_PATH}/External/JUCE/modules
       $<TARGET_PROPERTY:KitUI,INTERFACE_INCLUDE_DIRECTORIES>)
   ```

3. Write a header such as `Source/Libraries/JuceInterface.h` that includes the JUCE and KitUI headers you use, and write `import "Libraries/JuceInterface.h";` in module files.

## The files in Tools/

| File | What it does |
|---|---|
| `Init.cmake` | the setup script (see above) |
| `JuceKit.cmake` | loads all of the `.cmake` files below |
| `Project.cmake` | `jucekit_project()`: builds the modules in `JuceKit.json` |
| `Modules.cmake` | `jucekit_module()` and `jucekit_standard_library()`, to declare modules in CMake yourself |
| `HeaderUnits.cmake` | builds each header that a file imports with quotes |
| `Checks.cmake` | `jucekit_checks()`, the source checks. Usable on its own. |
| `Toolchain.cmake` | picks the compiler for each system, and finds Ninja when it is not on your `PATH` |
| `Include/JuceKit/StandardMacros.h` | the standard macros, which `import std;` leaves out |
| `CheckLayers.py`, `CheckHeaderOverviews.py`, `CheckConditions.py` | the source checks themselves |
| `Tests/` | the tools' own tests |

The top of each `.cmake` file explains its functions and their arguments.

## Declaring modules without JuceKit.json

If you prefer to list modules in CMake yourself, skip `JuceKit.json` and call `jucekit_module()` once per module:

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

- `jucekit_standard_library` builds the standard library's module, which `import std;` needs. Every module links it.
- `set(CMAKE_CXX_SCAN_FOR_MODULES OFF)` before adding other libraries stops CMake from searching their files for modules, which they do not use. The tools still search your own module files.
- A module can import only the modules it links. So if `My.Core` writes `import My.App;`, the compiler refuses it.

## How imported headers are built

When CMake finishes reading your `CMakeLists.txt`, the tools read every `import "...";` line in your project's own libraries and programs, and compile each header named there once:

- A header is looked for next to the file that imports it first, then in that library's include folders.
- It is compiled with the settings of the importing library that the other importers are built on, so all of them can use the one result.
- Each module file is given the headers it imports, and the headers imported by the modules it links.

Libraries added with `add_subdirectory`, such as JUCE, are not read.

## Source checks

Three optional checks run as tests through `ctest`. Turn them on in `CMakeLists.txt`:

```cmake
jucekit_checks(HEADERS ${CMAKE_CURRENT_SOURCE_DIR}/Source)
```

- **`SourceLayers`** fails when two folders under `Source` use each other, when a folder uses a library it is not allowed to, or when a `.cpp` file imports a module its own module already gives it. It runs when `JuceKit.json` has a `"layers"` section (below). Run it by hand with `python3 External/JuceKit/Tools/CheckLayers.py --check`.
- **`HeaderOverviews`**, added by `HEADERS`, fails when a header or module file does not start with a comment that describes it.
- **`JuceConditions`**, also added by `HEADERS`, fails when a file tests a JUCE macro, as in `#if JUCE_WINDOWS`, without importing JUCE above the test. The compiler treats an unknown macro as 0, so it would leave that code out on every system and say nothing. Import the header that holds JUCE, such as `import "Libraries/Juce.h";`. A module import does not carry macros.

A `.cpp` file that starts with `module App.Core;` receives everything the module's `.cppm` files import. It imports only what they do not: a header whose macros it uses, or a partition the module keeps to itself (`import :Detail;`).

To use only the checks, include `Tools/Checks.cmake` on its own; `JuceKit.json` then needs only `"layers"`.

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

- `roots`: the folders to check. `Source` when left out. A folder is named by its path inside a root, so `Source/Core` is `Core`.
- `external`: for each folder, the library headers it may not use, by the start of their path, with `allow` for exceptions. A header that a folder reaches through an imported header counts as used.
- `testOnly`: names that a module offers only for its tests. Any other folder that uses one fails the check.

## Testing the tools

From the JuceKit folder:

```sh
python3 -B Tools/Tests/TestLayers.py
python3 -B Tools/Tests/TestHeaderOverviews.py
python3 -B Tools/Tests/TestConditions.py
cmake -DWORK=build/ToolsTest -P Tools/Tests/TestProject.cmake
```

The first three test the source checks. `TestProject.cmake` copies the small project in `Tools/Tests/Project` into `build/ToolsTest`, sets it up with `Init.cmake` the way a user would, builds it and runs its test. GitHub runs them on macOS, Linux and Windows for every change to the tools.
