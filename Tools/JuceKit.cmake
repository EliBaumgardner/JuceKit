# Includes all of JuceKit's build tools. A project that wants only some includes those files:
#   Project.cmake      jucekit_project, which builds the modules JuceKit.json lists
#   Modules.cmake      jucekit_standard_library and jucekit_module, to declare modules by hand
#   HeaderUnits.cmake  builds each header a file imports with `import "<file>";`
#   Checks.cmake       jucekit_checks; needs none of the others
# Project.cmake includes Modules.cmake, which includes HeaderUnits.cmake. None of them needs JUCE.

include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/Project.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/Checks.cmake")
