# ArsNova's build functions for a JUCE project made of C++20 named modules. A project includes this
# file once, after JUCE, and describes each module with one call. Adding a class is then writing its
# .cppm and .cpp with their module lines: nothing else in the project names them.
#
#   arsnova_standard_library(<target> [SETUP <function>])
#       std, the C++ standard library's own module, built from the source the library ships, in
#       place of the one CMake can build itself (CMAKE_CXX_MODULE_STD is turned off in the caller's
#       scope). A header unit is given this module's compiled form, so a header that starts with
#       `import std;` takes its standard declarations from it.
#   arsnova_header_unit(<name> HEADER <file> [IMPORTS <unit>...] [LINK <target>...] [SETUP <function>])
#       A header unit: a header compiled once, imported with `import "<file>";`. Unlike a named
#       module it carries the header's macros (jassert, JUCE_WINDOWS) and its internal constants
#       (juce::Colours). A header whose includes reach the C++ library starts with `import std;`:
#       clang otherwise keeps the header's own copy of std::string and the like, and a file that
#       imports std but reaches the unit only through another module's partition is refused those
#       definitions. IMPORTS names the units the header itself imports; it imports them with
#       `export import "<file>";`, since a plain import inside a header unit reaches no one who
#       imports the unit. Clang calls header units experimental and warns at each import; the
#       warning is turned off here.
#   arsnova_module(<target> MODULE <name> DIRECTORY <dir>
#                  [EXCLUDE <file>...] [UNITS <unit>...] [SETUP <function>])
#       A static library holding every .cpp and .cppm under <dir> whose module declaration names
#       <name>, so a file whose first module line names another module, or no module, is left out.
#       The module's interface partitions are re-exported through a generated partition,
#       <name>:Exports, which the primary interface imports with `export import :Exports;`.
#       A file added or removed is found by the next build; a file whose module line is changed
#       to another module, or from an internal partition to an exported one, needs CMake run again.
#   arsnova_use_units(<target> UNITS <unit>... [SOURCES <file>...])
#       Gives a target that is not a module of its own, such as a test program, the header units its
#       files import. Each of the target's sources, or only the SOURCES named, is compiled with the
#       units and rebuilt when one changes. A source's options are kept per directory, not per
#       target, so a target that shares a file with another, such as a library source also compiled
#       into the plugin target, names its own sources; so does a plugin target, so that JUCE's
#       wrapper sources compiled into it never load a unit. The sources are read when the directory's
#       CMakeLists.txt has finished, so sources added after the call are covered too.
#   arsnova_checks(LAYERS <file> ROOT <dir> HEADERS <dir>...)
#       Registers the layer and header-overview checks, and their own tests, with ctest.
#
# SETUP names a function of the project that takes a target and applies the compile settings every
# module of the project shares. A header unit takes the same function, because the compiler refuses
# to import a unit built with other language settings.

include_guard(GLOBAL)

set(ARSNOVA_CMAKE_DIR "${CMAKE_CURRENT_LIST_DIR}" CACHE INTERNAL "Directory of ArsNova's build functions")

if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
    set(arsnova_driver_prefix "/clang:")
else()
    set(arsnova_driver_prefix "")
endif()
set(ARSNOVA_DRIVER_PREFIX "${arsnova_driver_prefix}" CACHE INTERNAL "Prefix that passes a clang option through the clang-cl driver")

function(arsnova_standard_library target)
    cmake_parse_arguments(PARSE_ARGV 1 standard "" "SETUP" "")
    set(CMAKE_CXX_MODULE_STD OFF PARENT_SCOPE)
    if(NOT EXISTS "${CMAKE_CXX_STDLIB_MODULES_JSON}")
        message(FATAL_ERROR "Set CMAKE_CXX_STDLIB_MODULES_JSON to the C++ library's libc++.modules.json; `import std;` is built from the source it names.")
    endif()

    cmake_path(GET CMAKE_CXX_STDLIB_MODULES_JSON PARENT_PATH library_directory)
    file(READ "${CMAKE_CXX_STDLIB_MODULES_JSON}" manifest)

    string(JSON source  GET "${manifest}" modules 0 source-path)
    string(JSON include GET "${manifest}" modules 0 local-arguments system-include-directories 0)

    cmake_path(ABSOLUTE_PATH source  BASE_DIRECTORY "${library_directory}" NORMALIZE)
    cmake_path(ABSOLUTE_PATH include BASE_DIRECTORY "${library_directory}" NORMALIZE)

    add_library(${target} STATIC)
    target_sources(${target} PUBLIC FILE_SET CXX_MODULES BASE_DIRS "${include}" FILES "${source}")
    target_include_directories(${target} SYSTEM PRIVATE "${include}")
    if(standard_SETUP)
        cmake_language(CALL ${standard_SETUP} ${target})
    endif()
    target_compile_options(${target} PRIVATE -Wno-reserved-module-identifier)

    set(stamp "${CMAKE_CURRENT_BINARY_DIR}/ArsNova/${target}.stamp")
    add_custom_command(OUTPUT "${stamp}" COMMAND ${CMAKE_COMMAND} -E touch "${stamp}" DEPENDS "$<TARGET_FILE:${target}>" VERBATIM)
    add_custom_target(${target}Ready DEPENDS "${stamp}")
    set_target_properties(${target} PROPERTIES
            ARSNOVA_STANDARD_FILE  "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/${target}.dir/std.pcm"
            ARSNOVA_STANDARD_STAMP "${stamp}")
    set_property(GLOBAL PROPERTY ARSNOVA_STANDARD_TARGET ${target})
endfunction()

function(arsnova_header_unit name)
    cmake_parse_arguments(PARSE_ARGV 1 unit "" "HEADER;SETUP" "IMPORTS;LINK")
    if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        message(FATAL_ERROR "arsnova_header_unit builds header units with Clang only; ${CMAKE_CXX_COMPILER_ID} is configured.")
    endif()
    cmake_path(ABSOLUTE_PATH unit_HEADER BASE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" NORMALIZE OUTPUT_VARIABLE header)

    add_library(${name}Object OBJECT "${header}")
    if(unit_SETUP)
        cmake_language(CALL ${unit_SETUP} ${name}Object)
    endif()
    set_target_properties(${name}Object PROPERTIES CXX_SCAN_FOR_MODULES OFF)
    set(prefix "${ARSNOVA_DRIVER_PREFIX}")
    set_source_files_properties("${header}" TARGET_DIRECTORY ${name}Object PROPERTIES
            LANGUAGE CXX
            COMPILE_OPTIONS "${prefix}-fmodule-header=user;${prefix}-xc++-header;-Wno-unused-command-line-argument;-Wno-experimental-header-units")
    target_link_libraries(${name}Object PRIVATE ${unit_LINK})

    get_property(standard GLOBAL PROPERTY ARSNOVA_STANDARD_TARGET)
    if(standard)
        get_target_property(standard_file  ${standard} ARSNOVA_STANDARD_FILE)
        get_target_property(standard_stamp ${standard} ARSNOVA_STANDARD_STAMP)
        add_dependencies(${name}Object ${standard}Ready)
        set_property(SOURCE "${header}" TARGET_DIRECTORY ${name}Object APPEND PROPERTY COMPILE_OPTIONS "${prefix}-fmodule-file=std=${standard_file}")
        set_property(SOURCE "${header}" TARGET_DIRECTORY ${name}Object APPEND PROPERTY OBJECT_DEPENDS "${standard_stamp}")
    endif()

    set(unit_file "${CMAKE_CURRENT_BINARY_DIR}/ArsNova/${name}.pcm")
    add_custom_command(OUTPUT "${unit_file}"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_OBJECTS:${name}Object>" "${unit_file}"
            DEPENDS "$<TARGET_OBJECTS:${name}Object>"
            VERBATIM)
    add_custom_target(${name} DEPENDS "${unit_file}")
    set_target_properties(${name} PROPERTIES ARSNOVA_UNIT_FILE "${unit_file}" ARSNOVA_UNIT_IMPORTS "${unit_IMPORTS}")

    if(unit_IMPORTS)
        arsnova_use_units(${name}Object UNITS ${unit_IMPORTS} SOURCES "${header}")
    endif()
endfunction()

function(arsnova_use_units target)
    cmake_parse_arguments(PARSE_ARGV 1 use "" "" "UNITS;SOURCES")
    set(pending ${use_UNITS})
    set(visited "")
    while(pending)
        list(POP_FRONT pending unit)
        if(unit IN_LIST visited)
            continue()
        endif()
        list(APPEND visited ${unit})
        get_target_property(unit_file ${unit} ARSNOVA_UNIT_FILE)
        get_target_property(imports ${unit} ARSNOVA_UNIT_IMPORTS)
        set_property(TARGET ${target} APPEND PROPERTY ARSNOVA_UNIT_FILES "${unit_file}")
        if(imports)
            list(APPEND pending ${imports})
        endif()
        add_dependencies(${target} ${unit})
    endwhile()

    foreach(source IN LISTS use_SOURCES)
        cmake_path(ABSOLUTE_PATH source BASE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" NORMALIZE)
        set_property(TARGET ${target} APPEND PROPERTY ARSNOVA_UNIT_SOURCES "${source}")
    endforeach()

    get_target_property(deferred ${target} ARSNOVA_UNITS_DEFERRED)
    if(NOT deferred)
        set_property(TARGET ${target} PROPERTY ARSNOVA_UNITS_DEFERRED TRUE)
        cmake_language(EVAL CODE "cmake_language(DEFER CALL arsnova_apply_units [[${target}]])")
    endif()
endfunction()

function(arsnova_apply_units target)
    get_target_property(unit_files ${target} ARSNOVA_UNIT_FILES)
    get_target_property(named ${target} ARSNOVA_UNIT_SOURCES)
    list(REMOVE_DUPLICATES unit_files)

    if(named)
        set(sources ${named})
    else()
        get_target_property(listed ${target} SOURCES)
        get_target_property(interfaces ${target} CXX_MODULE_SET)
        set(sources "")
        foreach(source IN LISTS listed interfaces)
            if(source MATCHES "^\\$<.*:([^:>]+)>$")
                set(source "${CMAKE_MATCH_1}")
            elseif(source MATCHES "\\$<" OR NOT source)
                continue()
            endif()
            cmake_path(ABSOLUTE_PATH source BASE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" NORMALIZE)
            list(APPEND sources "${source}")
        endforeach()
    endif()

    list(TRANSFORM unit_files PREPEND "${ARSNOVA_DRIVER_PREFIX}-fmodule-file=" OUTPUT_VARIABLE options)
    list(APPEND options -Wno-experimental-header-units)
    get_property(standard GLOBAL PROPERTY ARSNOVA_STANDARD_TARGET)
    if(standard)
        get_target_property(standard_file ${standard} ARSNOVA_STANDARD_FILE)
        list(APPEND options "${ARSNOVA_DRIVER_PREFIX}-fmodule-file=std=${standard_file}")
    endif()
    foreach(source IN LISTS sources)
        get_property(compile_options SOURCE "${source}" TARGET_DIRECTORY ${target} PROPERTY COMPILE_OPTIONS)
        get_property(object_depends  SOURCE "${source}" TARGET_DIRECTORY ${target} PROPERTY OBJECT_DEPENDS)
        list(APPEND compile_options ${options})
        list(APPEND object_depends ${unit_files})
        list(REMOVE_DUPLICATES compile_options)
        list(REMOVE_DUPLICATES object_depends)
        set_property(SOURCE "${source}" TARGET_DIRECTORY ${target} PROPERTY COMPILE_OPTIONS ${compile_options})
        set_property(SOURCE "${source}" TARGET_DIRECTORY ${target} PROPERTY OBJECT_DEPENDS ${object_depends})
    endforeach()
endfunction()

function(arsnova_module target)
    cmake_parse_arguments(PARSE_ARGV 1 module "" "MODULE;DIRECTORY;SETUP" "EXCLUDE;UNITS")
    cmake_path(ABSOLUTE_PATH module_DIRECTORY BASE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" NORMALIZE OUTPUT_VARIABLE directory)
    list(TRANSFORM module_EXCLUDE PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/" REGEX "^[^/]" OUTPUT_VARIABLE excluded)

    file(GLOB_RECURSE candidates CONFIGURE_DEPENDS "${directory}/*.cpp" "${directory}/*.cppm")
    list(SORT candidates)
    string(REPLACE "." "\\." name "${module_MODULE}")

    set(implementations "")
    set(interfaces "")
    set(partitions "")
    foreach(file IN LISTS candidates)
        if(file IN_LIST excluded)
            continue()
        endif()
        file(STRINGS "${file}" declaration LIMIT_COUNT 1
                REGEX "^[ \t]*(export[ \t]+)?module[ \t]+[A-Za-z0-9_.]+[ \t]*(:[ \t]*[A-Za-z0-9_]+)?[ \t]*;")
        if(NOT declaration MATCHES "^[ \t]*(export[ \t]+)?module[ \t]+${name}[ \t]*(:[ \t]*([A-Za-z0-9_]+))?[ \t]*\\\\?;")
            continue()
        endif()
        if(CMAKE_MATCH_1 OR CMAKE_MATCH_3)
            list(APPEND interfaces "${file}")
        else()
            list(APPEND implementations "${file}")
        endif()
        if(CMAKE_MATCH_1 AND CMAKE_MATCH_3)
            list(APPEND partitions "export import :${CMAKE_MATCH_3}")
        endif()
    endforeach()

    set(generated "${CMAKE_CURRENT_BINARY_DIR}/ArsNova/${target}")
    list(JOIN partitions ";\n" exports)
    if(exports)
        string(APPEND exports ";\n")
    endif()
    file(CONFIGURE OUTPUT "${generated}/Exports.cppm"
            CONTENT "export module ${module_MODULE}:Exports;\n\n${exports}" @ONLY)

    add_library(${target} STATIC)
    target_sources(${target}
            PRIVATE ${implementations}
            PUBLIC FILE_SET CXX_MODULES BASE_DIRS "${directory}" "${generated}" FILES ${interfaces} "${generated}/Exports.cppm")
    if(module_SETUP)
        cmake_language(CALL ${module_SETUP} ${target})
    endif()
    if(module_UNITS)
        arsnova_use_units(${target} UNITS ${module_UNITS})
    endif()
endfunction()

function(arsnova_checks)
    cmake_parse_arguments(PARSE_ARGV 0 checks "" "LAYERS;ROOT" "HEADERS")
    find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
    set(tools "${ARSNOVA_CMAKE_DIR}")
    add_test(NAME LayerFixtures COMMAND "${Python3_EXECUTABLE}" "${tools}/TestLayers.py")
    add_test(NAME SourceLayers COMMAND "${Python3_EXECUTABLE}" "${tools}/CheckLayers.py" --check --root "${checks_ROOT}" --layers "${checks_LAYERS}")
    add_test(NAME HeaderOverviews COMMAND "${Python3_EXECUTABLE}" "${tools}/CheckHeaderOverviews.py" ${checks_HEADERS})
    add_test(NAME HeaderOverviewFixtures COMMAND "${Python3_EXECUTABLE}" "${tools}/TestHeaderOverviews.py")
endfunction()
