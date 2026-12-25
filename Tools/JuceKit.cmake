# Includes all of JuceKit's build tools. A project that wants only some includes those files:
#   Project.cmake      jucekit_project, which builds the modules JuceKit.json lists
#   Modules.cmake      jucekit_standard_library and jucekit_module, to declare modules by hand
#   HeaderUnits.cmake  builds each header a file imports with `import "<file>";`
#   Checks.cmake       jucekit_checks; needs none of the others
#   Plugin.cmake       jucekit_plugin, a JUCE plugin whose code is in modules
#   Tests.cmake        jucekit_catch and jucekit_test, Catch2 test programs
# Project.cmake includes Modules.cmake, which includes HeaderUnits.cmake. Only Plugin.cmake's
# functions, a test program that starts JUCE, and the module JuceKit.Core, need JUCE.

include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/Project.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/Checks.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/Plugin.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/Tests.cmake")
