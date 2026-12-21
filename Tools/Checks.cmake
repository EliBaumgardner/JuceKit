# The layer and header-overview checks registered with a project's ctest. Needs nothing else of
# JuceKit's tooling, so a project may include this file alone.
#
#   jucekit_checks([LAYERS <file>] [ROOT <dir>] [HEADERS <dir>...])
#       Registers with ctest the layer check when LAYERS names a layers file, read from ROOT (the
#       top-level source folder when left out), and the header-overview check when HEADERS names
#       folders. The checks' own tests are JuceKit's, in Tools/Tests, and are not registered here.

include_guard(GLOBAL)

set(JUCEKIT_CHECKS_DIR "${CMAKE_CURRENT_LIST_DIR}" CACHE INTERNAL "Directory of JuceKit's checks")

function(jucekit_checks)
    cmake_parse_arguments(PARSE_ARGV 0 checks "" "LAYERS;ROOT" "HEADERS")
    find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
    set(tools "${JUCEKIT_CHECKS_DIR}")
    if(NOT checks_ROOT)
        set(checks_ROOT "${CMAKE_SOURCE_DIR}")
    endif()
    if(checks_LAYERS)
        add_test(NAME SourceLayers COMMAND "${Python3_EXECUTABLE}" "${tools}/CheckLayers.py" --check --root "${checks_ROOT}" --layers "${checks_LAYERS}")
    endif()
    if(checks_HEADERS)
        add_test(NAME HeaderOverviews COMMAND "${Python3_EXECUTABLE}" "${tools}/CheckHeaderOverviews.py" ${checks_HEADERS})
    endif()
endfunction()
