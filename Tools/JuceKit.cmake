# JuceKit's build tooling for a C++ project made of C++20 named modules, built with Clang or MSVC.
# It stands apart from the KitUI component library in the same repository: a project takes the
# tooling with include(<JuceKit>/Tools/JuceKit.cmake), takes the components with
# add_subdirectory(<JuceKit>/UI), and may take either without the other. Nothing here needs JUCE.
# This file takes all of it; a project that wants only a part includes that part's file instead:
#   - Project.cmake: jucekit_project, which declares the modules JuceKit.json lists.
#   - Modules.cmake: jucekit_standard_library and jucekit_module, to declare modules by hand.
#   - HeaderUnits.cmake: builds each header a file imports as a header unit; Modules.cmake takes it.
#   - Checks.cmake: jucekit_checks, the layer and header-overview checks, which need none of the rest.
# Including Modules.cmake, HeaderUnits.cmake or this file turns on the header-unit scan for the
# project. Adding a class is writing its .cppm and .cpp with their module lines, and using a
# header is writing its import: nothing else names them.

include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/Project.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/Checks.cmake")
