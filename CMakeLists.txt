# JuceKit on its own: open this folder in an IDE, or build it to compile the module JuceKit.Core
# without a plugin and to run its own tests. A project that uses JuceKit does not add this file.
# It includes Tools/JuceKit.cmake, and builds the module with its own settings.
#
#   JUCEKIT_JUCE    the JUCE checkout to build against; External/JUCE, the submodule, when left out
#   JUCEKIT_CATCH2  a Catch2 checkout; with it JuceKit's own test programs are built

cmake_minimum_required(VERSION 3.28)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_SOURCE_DIR}/Tools/Toolchain.cmake)
endif()

project(JuceKit)

set(JUCEKIT_JUCE "${CMAKE_CURRENT_SOURCE_DIR}/External/JUCE" CACHE PATH "The JUCE checkout JuceKit is built against on its own")
set(JUCEKIT_CATCH2 "" CACHE PATH "A Catch2 checkout, which builds JuceKit's own test programs")

if(NOT EXISTS "${JUCEKIT_JUCE}/CMakeLists.txt")
    message(FATAL_ERROR "${JUCEKIT_JUCE} holds no JUCE. Run `git submodule update --init` in ${CMAKE_CURRENT_SOURCE_DIR}, or name a JUCE checkout with -DJUCEKIT_JUCE=<folder>.")
endif()

# Only the module is scanned for imports; JUCE is plain headers and sources.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

# In a Debug build libc++ checks an index into a span, array, vector or string and the value read
# from an optional, and stops the program on a wrong one. Set before JUCE is added so that every
# file of the build agrees on it.
add_compile_definitions($<$<CONFIG:Debug>:_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE>)

add_subdirectory("${JUCEKIT_JUCE}" "${CMAKE_BINARY_DIR}/JUCE")

include(Tools/JuceKit.cmake)

# In a plugin these come from the plugin's own definitions.
add_library(JuceKitAloneDefinitions INTERFACE)
target_compile_definitions(JuceKitAloneDefinitions INTERFACE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)

# JUCE hands a failed assertion to juce::Logger only with this definition, which is where the test
# main's AssertionLog counts it. A Debug build checks assertions anyway.
add_compile_definitions($<$<CONFIG:Debug>:JUCE_LOG_ASSERTIONS=1>)

function(jucekit_alone target)
    jucekit_plugin_module(${target})
    target_link_libraries(${target} PRIVATE JuceKitAloneDefinitions)
endfunction()

jucekit_project(SETUP jucekit_alone)

jucekit_checks(HEADERS ${CMAKE_CURRENT_SOURCE_DIR}/Core ${CMAKE_CURRENT_SOURCE_DIR}/Tests)

# JuceKit's own test programs need a Catch2 checkout, which a plugin project has and JuceKit does
# not: -DJUCEKIT_CATCH2=<folder> names one. JuceKit_Tests runs the module's own tests. No plugin is
# built here, so the programs compile the JUCE modules themselves. JuceKit_HostPort stands in for
# a plugin in a music application: it owns a HostTestPort over a processor that only keeps its
# state, and the launcher's test_host_port.py talks to it with the client run-plugin uses.

if(JUCEKIT_CATCH2)
    jucekit_catch("${JUCEKIT_CATCH2}")

    set(juce_modules
            juce::juce_core
            juce::juce_data_structures
            juce::juce_events
            juce::juce_graphics
            juce::juce_gui_basics
            juce::juce_gui_extra
            juce::juce_audio_basics
            juce::juce_audio_devices
            juce::juce_audio_formats
            juce::juce_audio_processors
    )

    jucekit_test(JuceKit_Tests
            SOURCES ${JUCEKIT_CORE_TESTS} ${JUCEKIT_INTERFACE_TESTS}
            LIBRARIES JuceKitCore ${juce_modules} JuceKitAloneDefinitions
    )

    add_executable(JuceKit_HostPort Tests/Support/HostPortProgram.cpp)
    jucekit_alone(JuceKit_HostPort)
    target_link_libraries(JuceKit_HostPort PRIVATE JuceKitCore ${juce_modules})

    find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
    add_test(NAME LauncherHostPort
            COMMAND "${Python3_EXECUTABLE}" -B -m unittest discover -s tests -p test_host_port.py
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/Launcher")
    # HostTestPort listens in a Debug build, or in any build configured with
    # JUCEKIT_HOST_TEST_PORT_IN_RELEASE, so only there is there a port for the test to talk to.
    set_tests_properties(LauncherHostPort PROPERTIES
            ENVIRONMENT "JUCEKIT_HOST_PORT_PROGRAM=$<TARGET_FILE:JuceKit_HostPort>"
            DISABLED $<NOT:$<OR:$<CONFIG:Debug>,$<BOOL:${JUCEKIT_HOST_TEST_PORT_IN_RELEASE}>>>)
endif()
