# The layer, header-overview and JUCE-condition checks registered with a project's ctest. Needs nothing else of
# JuceKit's tooling, so a project may include this file alone.
#
#   jucekit_checks([LAYERS <file>] [ROOT <dir>] [HEADERS <dir>...])
#       Registers with ctest the layer check when JuceKit.json in ROOT (the top-level source folder
#       when left out) has a "layers" section, or when LAYERS names another file of layer rules, and
#       the header-overview and JUCE-condition checks when HEADERS names folders. Editing JuceKit.json makes the next
#       build run CMake again. The checks' own tests are JuceKit's, in Tools/Tests, and are not
#       registered here.

include_guard(GLOBAL)

set(JUCEKIT_CHECKS_DIR "${CMAKE_CURRENT_LIST_DIR}" CACHE INTERNAL "Directory of JuceKit's checks")

function(jucekit_checks)
    cmake_parse_arguments(PARSE_ARGV 0 checks "" "LAYERS;ROOT" "HEADERS")
    find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
    set(tools "${JUCEKIT_CHECKS_DIR}")
    if(NOT checks_ROOT)
        set(checks_ROOT "${CMAKE_SOURCE_DIR}")
    endif()
    set(config "${checks_ROOT}/JuceKit.json")
    if(NOT checks_LAYERS AND EXISTS "${config}")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${config}")
        file(READ "${config}" contents)
        string(JSON layers ERROR_VARIABLE missing GET "${contents}" layers)
        if(NOT missing)
            set(checks_LAYERS "${config}")
        endif()
    endif()
    if(checks_LAYERS)
        add_test(NAME SourceLayers COMMAND "${Python3_EXECUTABLE}" "${tools}/CheckLayers.py" --check --root "${checks_ROOT}" --layers "${checks_LAYERS}")
    endif()
    if(checks_HEADERS)
        add_test(NAME HeaderOverviews COMMAND "${Python3_EXECUTABLE}" "${tools}/CheckHeaderOverviews.py" ${checks_HEADERS})
        add_test(NAME JuceConditions COMMAND "${Python3_EXECUTABLE}" "${tools}/CheckConditions.py" ${checks_HEADERS})
    endif()
endfunction()
