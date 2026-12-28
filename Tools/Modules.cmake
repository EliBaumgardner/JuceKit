# Declares C++20 named modules by hand. Includes HeaderUnits.cmake.
#
#   jucekit_standard_library(<target> [SETUP <function>])
#       Builds the std module from the source the C++ library ships (found through
#       CMAKE_CXX_STDLIB_MODULES_JSON) instead of CMake's own, and turns CMAKE_CXX_MODULE_STD off.
#   jucekit_module(<target> MODULE <name> DIRECTORY <dir> [EXCLUDE <file>...] [SETUP <function>])
#       A static library of every .cpp and .cppm under <dir> whose module line names <name>.
#       Every .cppm is a partition (`export module <name>:<Part>;`). The module's primary interface,
#       the file `import <name>;` reads, is written by the build: it exports every exported
#       partition, so no file in <dir> may declare it. Adding or removing a file needs no CMake
#       run; moving a file to another module, or between internal and exported, does.
#
# SETUP is a project function that takes a target and applies the project's shared settings
# (language level, warnings, include folders). JuceKit sets what modules need: module scanning for
# every file that imports or declares a module, and Clang's -fmodules-reduced-bmi.
#
# JUCEKIT_WARNINGS are the warnings for a project's own files, which Plugin.cmake gives a plugin's
# modules and Tests.cmake a test program's files. Three of them stop the build, because each is a
# fault and not a matter of style: a switch that misses a value of its enum, an expression whose
# value is dropped, and a function that can end without returning its value.
#
# A file under a module's folder whose module line names a module no jucekit_module call builds,
# such as a misspelt one, is compiled into nothing. Configuring says so with a warning.

include_guard(GLOBAL)

if(MSVC)
    set(JUCEKIT_WARNINGS /W4 CACHE INTERNAL "Warnings for a project's own files")
else()
    set(JUCEKIT_WARNINGS -Wall -Wextra -Wno-unused-parameter -Werror=switch -Werror=unused-value -Werror=return-type
            CACHE INTERNAL "Warnings for a project's own files")
endif()

if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 23)
    message(FATAL_ERROR "JuceKit needs Clang 23 or later, and ${CMAKE_CXX_COMPILER} is Clang ${CMAKE_CXX_COMPILER_VERSION}. "
            "Clang 22 and earlier refuse a library header that follows `import std;` in an imported header.")
endif()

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

        file(READ "${CMAKE_CXX_STDLIB_MODULES_JSON}" manifest)
        string(JSON source  GET "${manifest}" modules 0 source-path)
        string(JSON include GET "${manifest}" modules 0 local-arguments system-include-directories 0)

        # The manifest's paths are relative to its own folder. When the manifest is reached through a
        # link in another folder (Debian links it into the multiarch lib folder), its real folder is used.
        cmake_path(GET CMAKE_CXX_STDLIB_MODULES_JSON PARENT_PATH library_directory)
        cmake_path(ABSOLUTE_PATH source BASE_DIRECTORY "${library_directory}" NORMALIZE OUTPUT_VARIABLE source_file)
        if(NOT EXISTS "${source_file}")
            file(REAL_PATH "${CMAKE_CXX_STDLIB_MODULES_JSON}" manifest_file)
            cmake_path(GET manifest_file PARENT_PATH library_directory)
        endif()
        cmake_path(ABSOLUTE_PATH source  BASE_DIRECTORY "${library_directory}" NORMALIZE)
        cmake_path(ABSOLUTE_PATH include BASE_DIRECTORY "${library_directory}" NORMALIZE)
        set(extension pcm)
    endif()

    # CMake 4.5 and later build their own std module for every file they scan, from the manifest
    # CMAKE_CXX_STDLIB_MODULES_JSON names. JuceKit's header units need the std module at a path
    # known when CMake runs, so CMake is given a manifest whose only module is an empty placeholder,
    # and this target's std stays the only one.
    if(CMAKE_VERSION VERSION_GREATER_EQUAL 4.5)
        set(placeholder "${CMAKE_BINARY_DIR}/JuceKit/Placeholder")
        file(WRITE "${placeholder}/Placeholder.cppm" "export module JuceKitPlaceholder;\n")
        file(WRITE "${placeholder}/modules.json" "{\"version\": 1, \"revision\": 1, \"modules\": [{\"logical-name\": \"JuceKitPlaceholder\", \"source-path\": \"Placeholder.cppm\"}]}\n")
        cmake_language(EVAL CODE "cmake_language(DEFER DIRECTORY [[${CMAKE_SOURCE_DIR}]] CALL set CMAKE_CXX_STDLIB_MODULES_JSON [[${placeholder}/modules.json]])")
    endif()

    add_library(${target} STATIC)
    target_sources(${target} PUBLIC FILE_SET CXX_MODULES BASE_DIRS "${include}" FILES "${source}")
    target_include_directories(${target} SYSTEM PRIVATE "${include}")
    if(standard_SETUP)
        cmake_language(CALL ${standard_SETUP} ${target})
    endif()
    jucekit_reduced_interfaces(${target} "${source}")
    target_compile_options(${target} PRIVATE $<$<CXX_COMPILER_ID:Clang>:-Wno-reserved-module-identifier>)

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
            if(declaration)
                set_property(GLOBAL APPEND PROPERTY JUCEKIT_MODULE_FILES_PASSED "${file}")
            endif()
            continue()
        endif()
        set_property(GLOBAL APPEND PROPERTY JUCEKIT_MODULE_FILES_TAKEN "${file}")
        if(CMAKE_MATCH_1 AND NOT CMAKE_MATCH_3)
            message(FATAL_ERROR "${file} declares `export module ${module_MODULE};`, which JuceKit writes. "
                    "Delete the file if it only exports the module's parts. If it declares anything of its own, name it as a part: `export module ${module_MODULE}:<Part>;`.")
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
    set(primary "${generated}/${module_MODULE}.cppm")
    file(CONFIGURE OUTPUT "${primary}" CONTENT "export module ${module_MODULE};\n\n${exports}" @ONLY)

    add_library(${target} STATIC)
    target_sources(${target}
            PRIVATE ${implementations}
            PUBLIC FILE_SET CXX_MODULES BASE_DIRS "${directory}" "${generated}" FILES ${interfaces} "${primary}")
    if(module_SETUP)
        cmake_language(CALL ${module_SETUP} ${target})
    endif()
    jucekit_reduced_interfaces(${target} "${implementations};${interfaces};${primary}")
    set_target_properties(${target} PROPERTIES CXX_SCAN_FOR_MODULES ON JUCEKIT_MODULE TRUE)

    get_property(reported GLOBAL PROPERTY JUCEKIT_MODULE_FILES_REPORTED)
    if(NOT reported)
        set_property(GLOBAL PROPERTY JUCEKIT_MODULE_FILES_REPORTED TRUE)
        cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL jucekit_report_module_files_left_out)
    endif()
endfunction()

# Runs once, when the whole project has been read: a file one module passed over may belong to
# another module in the same folder, so only then is it known that no module took it.
function(jucekit_report_module_files_left_out)
    get_property(passed GLOBAL PROPERTY JUCEKIT_MODULE_FILES_PASSED)
    get_property(taken GLOBAL PROPERTY JUCEKIT_MODULE_FILES_TAKEN)
    list(REMOVE_DUPLICATES passed)
    foreach(file IN LISTS passed)
        if(NOT file IN_LIST taken)
            message(WARNING "${file} is in no build: its module line names a module that no jucekit_module call builds. "
                    "Correct the name, or move the file out of the module's folder.")
        endif()
    endforeach()
endfunction()

# Clang's -fmodules-reduced-bmi goes on each file, not on the target: CMake 4.5 compiles a module
# again for every program or test whose target options differ from the module's, and a second std
# or module beside the one the header units read breaks the build.
function(jucekit_reduced_interfaces target sources)
    foreach(source IN LISTS sources)
        set_property(SOURCE "${source}" TARGET_DIRECTORY ${target} APPEND PROPERTY COMPILE_OPTIONS
                "$<$<CXX_COMPILER_ID:Clang>:${JUCEKIT_DRIVER_PREFIX}-fmodules-reduced-bmi>")
    endforeach()
endfunction()
