# JuceKit Tools

JuceKit teaches CMake how to build a project organised into named C++ modules. You list each module's folder and dependencies in `JuceKit.json`. JuceKit finds the source files in those folders and builds a library for each module. The application links the libraries it needs.

For example, an application can import a word counter from a separate library. The library declares which functions other modules can use. The application imports the library by name and calls the counter. The [test project](../Tools/Tests/Project) exercises both the import and the final link.

The build tools work without JUCE. If you use `JuceKit.Core`, the same tools build it with your plugin’s settings.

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

- **`JuceKit.json`** lists your modules. The script finds each `.cppm` file that starts with `export module <Name>:<Part>;`, and records each module with the folder its files share. If it finds none, it lists one module, `<YourProject>.Core`, in `Source/Core`.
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

A module is one or more files. Each file is a part of it, called a partition, and is named `Module:Part`.

C++ also needs one file that declares the module as a whole, starting `export module My.Core;`. The tools write that file for you, in the build folder, and it offers every part you mark `export`. If one of your own files declares it, CMake stops and tells you to delete the file or name it as a part.

| To | Do this | Rerun CMake? |
|---|---|---|
| add a class to a module | write `Counter.cppm`, starting with `export module My.Core:Counter;`, for the declarations. Write `Counter.cpp`, starting with `module My.Core;`, for the function bodies. | no |
| hide a declaration from other modules | put it in a part without `export`, starting with `module My.Core:Detail;`, and write `import :Detail;` in the files of the module that use it | only when a file changes between hidden and offered, or moves to another module |
| add a module | make its folder, write its first class there, and add the module to `JuceKit.json` | happens by itself |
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

## Using JUCE or JuceKit.Core from modules

JUCE must be compiled once, inside your app or plugin. So module files do not link JUCE; they only see its headers, with the plugin's own compile definitions. [Kit-Cat's `CMakeLists.txt`](https://github.com/EliBaumgardner/Kit-Cat/blob/main/CMakeLists.txt) is a complete example.

**With `JuceKit.Core`.** The module brings JUCE's headers with it:

1. Add JUCE with `add_subdirectory` and declare the plugin with `jucekit_plugin`, both above `jucekit_project()`.
2. List the module in `JuceKit.json` without a folder, `"JuceKit.Core": { "privateUses": ["<plugin>PluginDefinitions"] }`, and add `JuceKit.Core` to the `uses` of each module that imports it.
3. In a module file, write `import "JuceKit/JuceProcessor.h";` for JUCE's audio and data modules or `import "JuceKit/JuceInterface.h";` for those and its window modules, and `import JuceKit.Core;`.
4. Link the plugin with `jucekit_link_plugin`, naming `JuceKitCore` among its modules.

`jucekit_project` then builds `JuceKit.Core` from JuceKit's own folder with your project's settings. What the module links (its fonts, its icons, the terminal emulator, JUCE's include folders) is declared in JuceKit's `Core/Libraries.cmake`, which `jucekit_project` reads.

**With JUCE alone.** Make a library with no files that only gives out JUCE's headers, add it to the modules' `uses`, and import a header of your own:

```cmake
add_library(MyJuceHeaders INTERFACE)
target_include_directories(MyJuceHeaders INTERFACE ${JUCEKIT_PATH}/External/JUCE/modules)
```

Write a header such as `Source/Libraries/Juce.h` that starts with `import std;` and includes the JUCE headers you use, and write `import "Libraries/Juce.h";` in module files.

## The files in Tools/

| File | What it does |
|---|---|
| `Init.cmake` | the setup script (see above) |
| `JuceKit.cmake` | loads all of the `.cmake` files below |
| `Project.cmake` | `jucekit_project()`: builds the modules in `JuceKit.json` |
| `Modules.cmake` | `jucekit_module()` and `jucekit_standard_library()`, to declare modules in CMake yourself |
| `HeaderUnits.cmake` | builds each header that a file imports with quotes |
| `Checks.cmake` | `jucekit_checks()`, the source checks. Usable on its own. |
| `Plugin.cmake` | `jucekit_plugin()`, `jucekit_plugin_module()` and `jucekit_link_plugin()`: a JUCE plugin whose code is in modules. Needs JUCE. |
| `Tests.cmake` | `jucekit_catch()` and `jucekit_test()`: Catch2 test programs registered with `ctest`. Needs JUCE only for a test program that starts it. |
| `Toolchain.cmake` | picks the compiler for each system, and finds Ninja when it is not on your `PATH` |
| `Include/JuceKit/StandardMacros.h` | the standard macros, which `import std;` leaves out |
| `Include/JuceKit/Catch2.h` | Catch2 with its macros (`TEST_CASE`, `REQUIRE`), for a test file to import |
| `Include/JuceKit/System.h` | the operating system's own functions, for the few files that call them directly |
| `Include/JuceKit/InlineVector.h` | a list with a fixed capacity inside the object, which never allocates. It needs no JUCE and no module, so code that may import neither can include it. |
| `Include/JuceKit/TrustedNonblocking.h` | the macro that marks a call Clang cannot prove safe on the audio thread |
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

## Plugins and their tests

`Tools/Plugin.cmake`, which `JuceKit.cmake` includes, declares a JUCE plugin whose code is in modules. Add JUCE first.

- `jucekit_plugin` takes the arguments of `juce_add_plugin` and also makes `<plugin>PluginDefinitions`, a library with the plugin's compile definitions. Each module that uses JUCE names it under `"privateUses"`. JUCE's web browser and curl are compiled out unless the arguments ask for them with `NEEDS_WEB_BROWSER TRUE` or `NEEDS_CURL TRUE`.
- `jucekit_plugin_module` gives a module the settings it needs to end up in a plugin. Call it from the function you pass to `jucekit_project`.
- `jucekit_link_plugin` links the plugin with your modules and compiles JUCE into it once. `<plugin>Program` is what a test program links to get the plugin.

`Tools/Tests.cmake`, which `JuceKit.cmake` also includes, declares test programs. It can be included without `Plugin.cmake`.

- `jucekit_catch` adds a Catch2 checkout and turns on `ctest`.
- `jucekit_test` makes a test program and registers each of its tests with `ctest`. With `NO_JUCE` its `main` is Catch2's. Otherwise its `main` starts JUCE first: the file `MAIN` names, or `JuceKit.Core`'s own when the project uses that module.

GitHub can run the tests for you. `.github/workflows/plugin-tests.yml` in JuceKit is a workflow a project calls from its own: it runs the tests under AddressSanitizer and UndefinedBehaviorSanitizer, and a realtime test under RealtimeSanitizer.

## Source checks

Three optional checks run as tests through `ctest`. Turn them on in `CMakeLists.txt`:

```cmake
jucekit_checks(HEADERS ${CMAKE_CURRENT_SOURCE_DIR}/Source)
```

- **`SourceLayers`** fails when two folders under `Source` use each other, when a folder uses a library or makes a call it is not allowed to, or when a `.cpp` file imports a module its own module already gives it. A folder uses another when one of its files imports or includes a file there, and also when it names a class, struct, enum or namespace declared there without an import: a `.cpp` that starts with `module App.Core;` sees its whole module, and a forward declaration (`class Theme;`) stands in for an import, so neither needs a line that would show the dependency. It runs when `JuceKit.json` has a `"layers"` section (below). Run it by hand with `python3 External/JuceKit/Tools/CheckLayers.py --check`.
- **`HeaderOverviews`**, added by `HEADERS`, fails when a header or module file does not start with a comment that describes it.
- **`JuceConditions`**, also added by `HEADERS`, fails when a file tests a JUCE macro, as in `#if JUCE_WINDOWS`, without importing JUCE above the test. The compiler treats an unknown macro as 0, so it would leave that code out on every system and say nothing. Import the header that holds JUCE, such as `import "Libraries/Juce.h";`. A module import does not carry macros.

A `.cpp` file that starts with `module App.Core;` receives everything the module's `.cppm` files import. It imports only what they do not: a header whose macros it uses, or a partition the module keeps to itself (`import :Detail;`).

To use only the checks, include `Tools/Checks.cmake` on its own; `JuceKit.json` then needs only `"layers"`.

```json
{
  "modules": { ... },
  "layers": {
    "roots": ["Source"],
    "testRoots": ["Tests"],
    "external": {
      "Core": { "deny": ["juce_", "JuceKit.Core"] },
      "Processor": { "deny": ["juce_gui_basics/", "KitUI::"], "allow": ["KitUI::Theme"] }
    },
    "confined": { ".getProperty(": ["Processor/Schema"] },
    "testOnly": { "Processor": ["EventManager"] }
  }
}
```

- `roots`: the folders to check. `Source` when left out. A folder is named by its path inside a root, so `Source/Core` is `Core`.
- `testRoots`: the folders of tests, checked in the same tree as `roots`, so two test folders that depend on each other fail the check. Their files may use `testOnly` names and make `confined` calls. `--tests <folder>` names one on the command line.
- `external`: for each folder, what it may not use, with `allow` for exceptions. An entry is the start of a library header's path, of a library module's name or of a qualified name, such as `KitUI::`. A folder denied a namespace's names is also denied `using namespace` on it and a namespace alias for it, which would let every later name go unqualified. A header that a folder reaches through an imported header counts as used.
- `confined`: the text of a call and the only folders that may make it. Every other folder has to go through what those folders offer.
- `testOnly`: partitions that a module offers only for its tests. Any other folder that uses a type, function or variable one of them exports fails the check.

## Testing the tools

From the JuceKit folder:

```sh
python3 -B Tools/Tests/TestLayers.py
python3 -B Tools/Tests/TestHeaderOverviews.py
python3 -B Tools/Tests/TestConditions.py
cmake -DWORK=build/ToolsTest -P Tools/Tests/TestProject.cmake
```

The first three test the source checks. `TestProject.cmake` copies the small project in `Tools/Tests/Project` into `build/ToolsTest`, sets it up with `Init.cmake` the way a user would, builds it and runs its test. It then configures `Tools/Tests/Plugin`, which checks the definitions `jucekit_plugin` gives a plugin, with a stand-in for `juce_add_plugin` so that no JUCE is needed. GitHub runs them on macOS, Linux and Windows for every change to the tools.

## Testing JuceKit.Core

JuceKit holds its own code to the checks: `python3 Tools/CheckLayers.py --check`, run in the JuceKit folder, reads the `"layers"` section of JuceKit's own `JuceKit.json`. It fails when two folders of `Core/` use each other, and when one of the folders a processor uses (`Realtime/`, `Background/`, `State/`, `Patches/`, `Testing/`) names a window component.

The module's tests are in `Tests/`. A project that uses the module builds them into its own test programs (`JUCEKIT_CORE_TESTS`, `JUCEKIT_INTERFACE_TESTS`). JuceKit builds them itself when it is given a Catch2 checkout:

```sh
cmake -S . -B cmake-build-debug -G Ninja -DJUCEKIT_CATCH2=<Catch2 folder>
cmake --build cmake-build-debug
ctest --test-dir cmake-build-debug --output-on-failure
```

That builds two programs. `JuceKit_Tests` runs the module's tests. `JuceKit_HostPort` owns a `HostTestPort` over a processor that only keeps its state, and the test `LauncherHostPort` runs the launcher's `Launcher/tests/test_host_port.py` against it, so the port's C++ side and `run-plugin`'s Python side are tested against each other. `ctest` also runs the three source checks on `Core/` and `Tests/`. `-DJUCEKIT_JUCE=<JUCE folder>` builds against a JUCE checkout other than the submodule. GitHub runs all of it on macOS.

A test program whose main is `Tests/Support/JuceTestMain.cpp` fails when JUCE reports a failed assertion, a leaked object included: the main keeps a `JuceKit::AssertionLog`, which counts the lines and ends the program with an error. JUCE hands those lines to a logger only in a program built with `JUCE_LOG_ASSERTIONS=1`, so a project sets that definition for its Debug configuration, as JuceKit's own `CMakeLists.txt` does. Without it no assertion fails a test. Leave it out of a build that compiles assertions out with `JUCE_DISABLE_ASSERTIONS`, where it would switch them back on.
