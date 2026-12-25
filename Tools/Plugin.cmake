# Declares a JUCE plugin built from modules. Needs JUCE, added first. Includes Modules.cmake.
#
#   jucekit_plugin(<target> <argument>...)
#       juce_add_plugin with the same arguments, and what every plugin here sets: C++23 and a VST3
#       that does not replace a VST2. JUCE's web browser and curl are compiled out unless the
#       arguments ask for them with NEEDS_WEB_BROWSER TRUE or NEEDS_CURL TRUE, the arguments
#       juce_add_plugin itself reads. <target>PluginDefinitions is an INTERFACE library with the
#       plugin's compile definitions, which a module that uses JUCE takes through "privateUses":
#       JUCE is compiled once, into the plugin, and every file has to see the same JucePlugin_
#       settings as that code.
#   jucekit_plugin_module(<target>)
#       The settings of a module that ends up in a plugin: Source/ on the include path, hidden
#       symbols, JUCE's recommended flags and the usual warnings. A project calls it from the
#       SETUP function it gives jucekit_project and adds its own settings there.
#   jucekit_link_plugin(<target> MODULES <module target>... JUCE <JUCE module>...)
#       Links the plugin with its modules, the topmost first, and with the JUCE modules compiled
#       into it, and links each format. <target>Program is what a program links to get the plugin.
#       The modules call JUCE code compiled into the plugin, which stands before them on a link
#       line. A linker that reads each static library once, as GNU ld does, then misses JUCE files
#       only a module uses, so there the libraries are read as one group. Apple's linker needs none.

include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/Modules.cmake")

function(jucekit_plugin target)
    cmake_parse_arguments(plugin "" "NEEDS_WEB_BROWSER;NEEDS_CURL" "" ${ARGN})
    juce_add_plugin(${target} ${ARGN})
    target_compile_features(${target} PUBLIC cxx_std_23)
    target_compile_definitions(${target} PRIVATE JUCE_VST3_CAN_REPLACE_VST2=0)
    if(NOT plugin_NEEDS_WEB_BROWSER)
        target_compile_definitions(${target} PUBLIC JUCE_WEB_BROWSER=0)
    endif()
    if(NOT plugin_NEEDS_CURL)
        target_compile_definitions(${target} PUBLIC JUCE_USE_CURL=0)
    endif()

    add_library(${target}PluginDefinitions INTERFACE)
    target_compile_definitions(${target}PluginDefinitions INTERFACE
            $<TARGET_GENEX_EVAL:${target},$<TARGET_PROPERTY:${target},COMPILE_DEFINITIONS>>)
endfunction()

function(jucekit_plugin_module target)
    target_compile_features(${target} PUBLIC cxx_std_23)
    target_include_directories(${target} PUBLIC "${PROJECT_SOURCE_DIR}/Source")
    target_compile_options(${target} PRIVATE ${JUCEKIT_WARNINGS})
    set_target_properties(${target} PROPERTIES POSITION_INDEPENDENT_CODE ON CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
    target_link_libraries(${target} PRIVATE juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
endfunction()

function(jucekit_link_plugin target)
    cmake_parse_arguments(PARSE_ARGV 1 plugin "" "" "MODULES;JUCE")
    list(GET plugin_MODULES 0 topmost)
    target_link_libraries(${target}
            PRIVATE ${plugin_JUCE} ${topmost}
            PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

    add_library(${target}Program INTERFACE)
    if(CMAKE_LINK_GROUP_USING_RESCAN_SUPPORTED OR CMAKE_CXX_LINK_GROUP_USING_RESCAN_SUPPORTED)
        list(JOIN plugin_MODULES "," grouped)
        target_link_libraries(${target}Program INTERFACE "$<LINK_GROUP:RESCAN,${target},${grouped}>")
    else()
        target_link_libraries(${target}Program INTERFACE ${target})
    endif()

    get_target_property(formats ${target} JUCE_FORMATS)
    foreach(format IN LISTS formats)
        if(TARGET ${target}_${format})
            target_compile_features(${target}_${format} PRIVATE cxx_std_23)
            target_link_libraries(${target}_${format} PRIVATE ${target}Program)
        endif()
    endforeach()
endfunction()
