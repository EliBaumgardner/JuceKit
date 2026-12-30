# Declares Catch2 test programs. Includes Modules.cmake.
#
#   jucekit_catch(<folder>)
#       Adds the Catch2 checkout in <folder>, which may lie outside the project, and turns on ctest.
#   jucekit_test(<target> SOURCES <file>... LIBRARIES <library>... [DEFINITIONS <definition>...]
#                [NO_JUCE | MAIN <file>] [ALONE <tag>] [OPTIONS <option>...])
#       A Catch2 test program registered with ctest. With NO_JUCE its main is Catch2's own and the
#       program needs nothing of JUCE. Otherwise its main is MAIN, a file that starts JUCE before
#       the tests run; left out, it is JUCEKIT_TEST_MAIN, which a project has when its
#       JuceKit.json names the module JuceKit.Core, and which also points PatchFiles at a
#       temporary folder and fails the program on a failed JUCE assertion; that needs the
#       project's Debug build to define JUCE_LOG_ASSERTIONS=1. Tests with the tag ALONE names run one at a time and carry the tag's
#       name as their label. OPTIONS are compile options for the test files alone, not for JUCE
#       sources the program compiles. The project adds Catch2 with jucekit_catch first.
#       In a project with JUCE the program takes JUCE's recommended configuration and link-time
#       optimisation flags, the ones jucekit_plugin_module gives a module: CMake 4.5 compiles every
#       module again for a program whose flags differ from the module's, and a Release build, the
#       only one those optimisation flags change, then stops on the second copy.

include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/Modules.cmake")

macro(jucekit_catch folder)
    add_subdirectory("${folder}" "${CMAKE_BINARY_DIR}/Catch2")
    list(APPEND CMAKE_MODULE_PATH "${folder}/extras")
    include(Catch)
    enable_testing()
endmacro()

function(jucekit_test target)
    cmake_parse_arguments(PARSE_ARGV 1 test "NO_JUCE" "ALONE;MAIN" "SOURCES;LIBRARIES;DEFINITIONS;OPTIONS")
    set(main "${test_MAIN}")
    set(framework Catch2::Catch2)
    set(discovery DISCOVERY_MODE PRE_TEST)
    if(test_NO_JUCE)
        set(main "")
        set(framework Catch2::Catch2WithMain)
        set(discovery "")
    elseif(NOT main)
        set(main "${JUCEKIT_TEST_MAIN}")
        if(NOT main)
            message(FATAL_ERROR "jucekit_test(${target}): give MAIN <file>, the main that starts JUCE. JUCEKIT_TEST_MAIN, the default, exists only in a project whose JuceKit.json names the module JuceKit.Core.")
        endif()
    endif()

    add_executable(${target} ${main} ${test_SOURCES})
    target_compile_features(${target} PRIVATE cxx_std_23)
    target_compile_definitions(${target} PRIVATE ${test_DEFINITIONS})
    set_source_files_properties(${test_SOURCES} PROPERTIES COMPILE_OPTIONS "${JUCEKIT_WARNINGS};${test_OPTIONS}")
    set_target_properties(${target} PROPERTIES POSITION_INDEPENDENT_CODE ON)
    target_link_libraries(${target} PRIVATE ${test_LIBRARIES} ${framework})
    if(TARGET juce::juce_recommended_config_flags)
        target_link_libraries(${target} PRIVATE juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
    endif()

    if(test_ALONE)
        catch_discover_tests(${target} TEST_SPEC "~[${test_ALONE}]" ${discovery})
        catch_discover_tests(${target} TEST_SPEC "[${test_ALONE}]" ${discovery} PROPERTIES RUN_SERIAL TRUE LABELS ${test_ALONE})
    else()
        catch_discover_tests(${target} ${discovery})
    endif()
endfunction()
