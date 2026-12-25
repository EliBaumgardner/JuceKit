# Checks what jucekit_plugin defines, without JUCE: juce_add_plugin is a stand-in that makes an
# empty library, and configuring fails when a plugin's definitions are not the ones its arguments
# ask for. Nothing is built. Tools/Tests/TestProject.cmake configures it.

cmake_minimum_required(VERSION 3.28)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_SOURCE_DIR}/../../Toolchain.cmake)
endif()

project(PluginDefinitions LANGUAGES CXX)

file(WRITE "${CMAKE_BINARY_DIR}/Empty.cpp" "")

function(juce_add_plugin target)
    add_library(${target} STATIC "${CMAKE_BINARY_DIR}/Empty.cpp")
endfunction()

include(${CMAKE_CURRENT_SOURCE_DIR}/../../Plugin.cmake)

function(expect_definitions target)
    get_target_property(definitions ${target} INTERFACE_COMPILE_DEFINITIONS)
    if(NOT definitions)
        set(definitions "")
    endif()
    if(NOT "${definitions}" STREQUAL "${ARGN}")
        message(FATAL_ERROR "${target} gives its users [${definitions}], expected [${ARGN}].")
    endif()
endfunction()

jucekit_plugin(Plain)
jucekit_plugin(Browser NEEDS_WEB_BROWSER TRUE)
jucekit_plugin(Network NEEDS_CURL TRUE)
jucekit_plugin(Both NEEDS_WEB_BROWSER TRUE NEEDS_CURL TRUE)

expect_definitions(Plain JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
expect_definitions(Browser JUCE_USE_CURL=0)
expect_definitions(Network JUCE_WEB_BROWSER=0)
expect_definitions(Both)
