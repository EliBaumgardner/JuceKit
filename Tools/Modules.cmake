# C++20 named modules for a project built with JuceKit's tooling, with Clang or MSVC: the standard
# library's own module and one static library per module, each found by its module lines. Including
# this file also includes HeaderUnits.cmake, since a module file takes a library's headers as header
# units.
#
#   jucekit_standard_library(<target> [SETUP <function>])
#       std, the C++ standard library's own module, built from the source the library ships, in
#       place of the one CMake can build itself (CMAKE_CXX_MODULE_STD is turned off in the caller's
#       scope). A header unit is given this module's compiled form, so a header that starts with
#       `import std;` takes its standard declarations from it.
#   jucekit_module(<target> MODULE <name> DIRECTORY <dir> [EXCLUDE <file>...] [SETUP <function>])
#       A static library holding every .cpp and .cppm under <dir> whose module declaration names
#       <name>, so a file whose first module line names another module, or no module, is left out.
#       The module's interface partitions are re-exported through a generated partition,
#       <name>:Exports, which the primary interface imports with `export import :Exports;`.
#       A file added or removed is found by the next build; a file whose module line is changed
#       to another module, or from an internal partition to an exported one, needs CMake run again.
#
# SETUP names a function of the project that takes a target and applies the settings every module
# of the project shares: its language level, warnings, include folders, position-independent code,
# visibility. What modules need of the build JuceKit sets itself: a module's files and every file of
# the project that imports or declares a module are scanned for modules, and Clang writes a
# module's interface in its reduced form (-fmodules-reduced-bmi). A project may turn scanning off
# by default (CMAKE_CXX_SCAN_FOR_MODULES OFF) before it adds libraries that use no modules.

include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/HeaderUnits.cmake")

function(jucekit_standard_library target)
    cmake_parse_arguments(PARSE_ARGV 1 standard "" "SETUP" "")
    set(CMAKE_CXX_MODULE_STD OFF PARENT_SCOPE)
    if(MSVC)
        jucekit_microsoft_standard_source(source include)
        set(extension ifc)
    else()
        if(NOT EXISTS "${CMAKE_CXX_STDLIB_MODULES_JSON}")
            message(FATAL_ERROR "Set CMAKE_CXX_STDLIB_MODULES_JSON to the C++ library's libc++.modules.json; `import std;` is built from the source it names.")
        endif()

        cmake_path(GET CMAKE_CXX_STDLIB_MODULES_JSON PARENT_PATH library_directory)
        file(READ "${CMAKE_CXX_STDLIB_MODULES_JSON}" manifest)

        string(JSON source  GET "${manifest}" modules 0 source-path)
        string(JSON include GET "${manifest}" modules 0 local-arguments system-include-directories 0)

        cmake_path(ABSOLUTE_PATH source  BASE_DIRECTORY "${library_directory}" NORMALIZE)
        cmake_path(ABSOLUTE_PATH include BASE_DIRECTORY "${library_directory}" NORMALIZE)
        set(extension pcm)
    endif()

    add_library(${target} STATIC)
    target_sources(${target} PUBLIC FILE_SET CXX_MODULES BASE_DIRS "${include}" FILES "${source}")
    target_include_directories(${target} SYSTEM PRIVATE "${include}")
    if(standard_SETUP)
        cmake_language(CALL ${standard_SETUP} ${target})
    endif()
    target_compile_options(${target} PRIVATE $<$<CXX_COMPILER_ID:Clang>:-Wno-reserved-module-identifier ${JUCEKIT_DRIVER_PREFIX}-fmodules-reduced-bmi>)

    set(stamp "${CMAKE_CURRENT_BINARY_DIR}/JuceKit/${target}.stamp")
    add_custom_command(OUTPUT "${stamp}" COMMAND ${CMAKE_COMMAND} -E touch "${stamp}" DEPENDS "$<TARGET_FILE:${target}>" VERBATIM)
    add_custom_target(${target}Ready DEPENDS "${stamp}")
    set_target_properties(${target} PROPERTIES
            JUCEKIT_STANDARD_FILE  "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/${target}.dir/std.${extension}"
            JUCEKIT_STANDARD_STAMP "${stamp}")
    set_property(GLOBAL PROPERTY JUCEKIT_STANDARD_TARGET ${target})
endfunction()

function(jucekit_microsoft_standard_source source_output include_output)
    find_file(manifest_file NAMES modules.json
            HINTS "$ENV{VCToolsInstallDir}/modules"
            PATHS "${CMAKE_CXX_COMPILER}/../../../modules"
            NO_DEFAULT_PATH NO_CACHE)
    if(NOT manifest_file)
        message(FATAL_ERROR "No modules.json found beside ${CMAKE_CXX_COMPILER}: `import std;` needs Visual Studio 2022 17.6 or later, and CMake run from its developer prompt.")
    endif()
    cmake_path(GET manifest_file PARENT_PATH directory)
    file(READ "${manifest_file}" manifest)
    string(JSON count LENGTH "${manifest}" module-sources)
    set(source "")
    if(count GREATER 0)
        math(EXPR last "${count} - 1")
        foreach(index RANGE ${last})
            string(JSON entry GET "${manifest}" module-sources ${index})
            if(entry MATCHES "(^|[/\\\\])std\\.ixx$")
                cmake_path(ABSOLUTE_PATH entry BASE_DIRECTORY "${directory}" NORMALIZE OUTPUT_VARIABLE source)
            endif()
        endforeach()
    endif()
    if(NOT source)
        message(FATAL_ERROR "${manifest_file} names no std.ixx.")
    endif()
    cmake_path(GET source PARENT_PATH include)
    set(${source_output} "${source}" PARENT_SCOPE)
    set(${include_output} "${include}" PARENT_SCOPE)
endfunction()

function(jucekit_module target)
    cmake_parse_arguments(PARSE_ARGV 1 module "" "MODULE;DIRECTORY;SETUP" "EXCLUDE")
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

    set(generated "${CMAKE_CURRENT_BINARY_DIR}/JuceKit/${target}")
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
    target_compile_options(${target} PRIVATE $<$<CXX_COMPILER_ID:Clang>:${JUCEKIT_DRIVER_PREFIX}-fmodules-reduced-bmi>)
    set_target_properties(${target} PROPERTIES CXX_SCAN_FOR_MODULES ON JUCEKIT_MODULE TRUE)
endfunction()
