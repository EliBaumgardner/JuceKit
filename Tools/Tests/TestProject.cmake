# Sets up and builds Tools/Tests/Project the way a user would, from a copy in a scratch folder:
#
#     cmake -DWORK=<empty scratch folder> -P Tools/Tests/TestProject.cmake
#
# It copies the project, runs Init.cmake in it, checks that a module file with a misspelt module
# line is warned about, then configures with the debug preset Init wrote, checks that CMake makes
# no second copy of a module, builds and runs the project's test. It then
# configures Tools/Tests/Plugin, which checks what jucekit_plugin defines. Any step that fails
# stops it with that step's output. JuceKit's CI runs it on macOS, Linux and Windows.

cmake_minimum_required(VERSION 3.28)

if(NOT WORK)
    message(FATAL_ERROR "Pass -DWORK=<empty scratch folder>.")
endif()

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH tools)
set(project "${WORK}/Project")
file(REMOVE_RECURSE "${project}")
file(COPY "${CMAKE_CURRENT_LIST_DIR}/Project" DESTINATION "${WORK}")

function(run)
    execute_process(COMMAND ${ARGN} WORKING_DIRECTORY "${project}" RESULT_VARIABLE result)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "failed (${result}): ${ARGN}")
    endif()
endfunction()

run("${CMAKE_COMMAND}" -P "${tools}/Init.cmake")

# A module file whose module line is misspelt is in no build, and configuring has to say so. CMake
# wraps a warning's text to the width of a line, so where its lines break depends on how long the
# file's path is: any two words of the sentence may have a line break between them.
file(WRITE "${project}/Source/Core/Stray.cppm" "export module Smoke.Cor:Stray;\n")
execute_process(COMMAND "${CMAKE_COMMAND}" --preset debug WORKING_DIRECTORY "${project}"
        RESULT_VARIABLE result ERROR_VARIABLE warnings OUTPUT_QUIET)
file(REMOVE "${project}/Source/Core/Stray.cppm")
if(NOT result EQUAL 0 OR NOT warnings MATCHES "Stray\\.cppm[ \t\r\n]+is[ \t\r\n]+in[ \t\r\n]+no[ \t\r\n]+build")
    message(FATAL_ERROR "A module file with a misspelt module line was left out without a warning:\n${warnings}")
endif()

run("${CMAKE_COMMAND}" --preset debug)
file(READ "${project}/cmake-build-debug/build.ninja" build_rules)
string(REGEX MATCH "Smoke[A-Za-z]*@synth_[0-9]+" copy "${build_rules}")
if(copy)
    message(FATAL_ERROR "CMake compiles a second copy of a module (${copy}): a program's target options differ from the module's.")
endif()
run("${CMAKE_COMMAND}" --build --preset debug)
run("${CMAKE_CTEST_COMMAND}" --test-dir cmake-build-debug --output-on-failure)
run("${CMAKE_COMMAND}" -S "${CMAKE_CURRENT_LIST_DIR}/Plugin" -B "${WORK}/Plugin" -G Ninja)
message(STATUS "The test project was set up, built and run, and jucekit_plugin's definitions were checked.")
