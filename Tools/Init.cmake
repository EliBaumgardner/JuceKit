# Sets a project up to use JuceKit's tools. Run it in the project folder:
#
#     cmake -P <JuceKit>/Tools/Init.cmake
#
# It writes only files that are missing, never deletes anything, and is safe to run again:
#   - JuceKit.json: each module found under the project (.cppm files starting `export module <name>:<Part>;`),
#     with the folder its files share and the other found modules it imports. With none found,
#     <project>.Core in Source/Core.
#   - CMakePresets.json: debug and release builds with Ninja into cmake-build-debug and
#     cmake-build-release.
#   - CMakeLists.txt: written when missing. An existing one gets the toolchain line before
#     project() and the include of JuceKit.cmake and jucekit_project() after it. One that already
#     uses JuceKit is left alone; one that calls jucekit_module itself gets no JuceKit.json.
# JUCEKIT_PATH is written relative to the project when JuceKit is inside it or next to it, and
# as an absolute path otherwise. Hidden folders, build folders (build, cmake-build-*, out, _deps),
# External and JuceKit itself are not searched for modules.

cmake_minimum_required(VERSION 3.28)

set(root "${CMAKE_CURRENT_SOURCE_DIR}")
cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH jucekit)
cmake_path(RELATIVE_PATH jucekit BASE_DIRECTORY "${root}" OUTPUT_VARIABLE jucekit_relative)
if(IS_ABSOLUTE "${jucekit_relative}" OR jucekit_relative MATCHES "^\\.\\./\\.\\./")
    set(jucekit_path "${jucekit}")
else()
    set(jucekit_path "\${CMAKE_CURRENT_SOURCE_DIR}/${jucekit_relative}")
endif()

set(lists_file "${root}/CMakeLists.txt")
set(lists "")
if(EXISTS "${lists_file}")
    file(READ "${lists_file}" lists)
endif()

if(lists MATCHES "(^|\n)[ \t]*project[ \t]*\\([ \t\n]*([A-Za-z0-9_.+-]+)")
    set(project_name "${CMAKE_MATCH_2}")
else()
    cmake_path(GET root FILENAME project_name)
    string(MAKE_C_IDENTIFIER "${project_name}" project_name)
endif()

function(say text)
    message(STATUS "JuceKit init: ${text}")
endfunction()

function(write_new file content)
    if(EXISTS "${root}/${file}")
        say("${file} exists, left as it is")
    else()
        file(WRITE "${root}/${file}" "${content}")
        say("wrote ${file}")
    endif()
endfunction()

set(declares_by_hand FALSE)
if(lists MATCHES "jucekit_(module|standard_library)[ \t]*\\(" AND NOT lists MATCHES "jucekit_project[ \t]*\\(")
    set(declares_by_hand TRUE)
endif()

# Modules: every module a file under the project folder is part of, in the folder its files share.
file(GLOB_RECURSE candidates LIST_DIRECTORIES false RELATIVE "${root}" "${root}/*.cppm" "${root}/*.ixx")
list(SORT candidates)
set(names "")
cmake_path(IS_PREFIX root "${jucekit}" NORMALIZE jucekit_in_project)
foreach(file IN LISTS candidates)
    if(file MATCHES "(^|/)(\\.[^/]*|build|cmake-build-[^/]*|out|_deps|External)/")
        continue()
    endif()
    cmake_path(IS_PREFIX jucekit "${root}/${file}" NORMALIZE in_jucekit)
    if(in_jucekit AND jucekit_in_project)
        continue()
    endif()
    file(STRINGS "${root}/${file}" declaration LIMIT_COUNT 1
            REGEX "^[ \t]*(export[ \t]+)?module[ \t]+[A-Za-z0-9_.]+[ \t]*(:[ \t]*[A-Za-z0-9_]+)?[ \t]*;")
    if(declaration MATCHES "^[ \t]*(export[ \t]+)?module[ \t]+([A-Za-z0-9_.]+)")
        set(name "${CMAKE_MATCH_2}")
        cmake_path(GET file PARENT_PATH folder)
        if(NOT name IN_LIST names)
            list(APPEND names "${name}")
            set("folder_${name}" "${folder}")
        endif()
        set(shared "${folder_${name}}")
        cmake_path(IS_PREFIX shared "${folder}" NORMALIZE holds_file)
        while(shared AND NOT holds_file)
            cmake_path(GET shared PARENT_PATH shared)
            cmake_path(IS_PREFIX shared "${folder}" NORMALIZE holds_file)
        endwhile()
        set("folder_${name}" "${shared}")
    endif()
endforeach()

if(NOT names AND NOT declares_by_hand)
    set(name "${project_name}.Core")
    list(APPEND names "${name}")
    set("folder_${name}" "Source/Core")
    if(NOT EXISTS "${root}/Source/Core")
        file(MAKE_DIRECTORY "${root}/Source/Core")
        say("made Source/Core, the folder of the module ${name}")
    endif()
endif()

# What each module's folder imports of the others.
foreach(name IN LISTS names)
    set(folder "${folder_${name}}")
    file(GLOB_RECURSE files "${root}/${folder}/*.cppm" "${root}/${folder}/*.cpp" "${root}/${folder}/*.ixx")
    set(uses "")
    foreach(file IN LISTS files)
        file(STRINGS "${file}" imports REGEX "^[ \t]*(export[ \t]+)?import[ \t]+[A-Za-z0-9_.]+[ \t]*;")
        foreach(line IN LISTS imports)
            if(line MATCHES "import[ \t]+([A-Za-z0-9_.]+)[ \t]*\\\\?;" AND NOT CMAKE_MATCH_1 STREQUAL name AND CMAKE_MATCH_1 IN_LIST names)
                list(APPEND uses "${CMAKE_MATCH_1}")
            endif()
        endforeach()
    endforeach()
    list(REMOVE_DUPLICATES uses)
    list(SORT uses)
    set("uses_${name}" "${uses}")
endforeach()

if(declares_by_hand)
    say("CMakeLists.txt declares its modules with jucekit_module, so no JuceKit.json is written")
else()
    set(entries "")
    foreach(name IN LISTS names)
        set(entry "    \"${name}\": {\n      \"folder\": \"${folder_${name}}\"")
        if(uses_${name})
            list(JOIN "uses_${name}" "\", \"" joined)
            string(APPEND entry ",\n      \"uses\": [\"${joined}\"]")
        endif()
        string(APPEND entry "\n    }")
        list(APPEND entries "${entry}")
    endforeach()
    list(JOIN entries ",\n" body)
    write_new(JuceKit.json "{\n  \"modules\": {\n${body}\n  }\n}\n")
endif()

write_new(CMakePresets.json [=[{
  "version": 6,
  "configurePresets": [
    {
      "name": "debug",
      "generator": "Ninja",
      "binaryDir": "${sourceDir}/cmake-build-debug",
      "cacheVariables": { "CMAKE_BUILD_TYPE": "Debug" }
    },
    {
      "name": "release",
      "generator": "Ninja",
      "binaryDir": "${sourceDir}/cmake-build-release",
      "cacheVariables": { "CMAKE_BUILD_TYPE": "Release" }
    }
  ],
  "buildPresets": [
    { "name": "debug", "configurePreset": "debug" },
    { "name": "release", "configurePreset": "release" }
  ]
}
]=])

set(toolchain_lines "set(JUCEKIT_PATH \"${jucekit_path}\" CACHE PATH \"JuceKit checkout\")
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE \${JUCEKIT_PATH}/Tools/Toolchain.cmake)
endif()
")
set(project_lines "include(\${JUCEKIT_PATH}/Tools/JuceKit.cmake)
jucekit_project()
")

if(NOT EXISTS "${lists_file}")
    file(WRITE "${lists_file}" "cmake_minimum_required(VERSION 3.28)

${toolchain_lines}
project(${project_name} LANGUAGES C CXX)

${project_lines}")
    say("wrote CMakeLists.txt")
elseif(lists MATCHES "jucekit_")
    say("CMakeLists.txt already uses JuceKit, left as it is")
elseif(NOT lists MATCHES "(^|\n)([ \t]*project[ \t]*\\([^)]*\\)[^\n]*\n?)")
    say("CMakeLists.txt has no project() line; add these lines before and after it:\n${toolchain_lines}\n${project_lines}")
else()
    string(FIND "${lists}" "${CMAKE_MATCH_2}" start)
    string(LENGTH "${CMAKE_MATCH_2}" length)
    math(EXPR end "${start} + ${length}")
    string(SUBSTRING "${lists}" 0 ${start} before)
    string(SUBSTRING "${lists}" ${end} -1 after)
    set(project_line "${CMAKE_MATCH_2}")
    if(NOT project_line MATCHES "\n$")
        string(APPEND project_line "\n")
    endif()
    if(before AND NOT before MATCHES "\n\n$")
        string(APPEND before "\n")
    endif()
    file(WRITE "${lists_file}" "${before}${toolchain_lines}\n${project_line}\n${project_lines}${after}")
    say("added the toolchain line before project() and jucekit_project() after it in CMakeLists.txt")
endif()

say("done; build with `cmake --preset debug` and `cmake --build --preset debug`")
