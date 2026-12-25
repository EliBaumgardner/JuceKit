# The libraries JuceKit.Core is built on, which jucekit_project adds when a project's JuceKit.json
# names that module: the fonts and icons it draws with, libvterm for the terminal, the macOS window
# calls, whether HostTestPort listens, and the include folders of JUCE and of the header units in
# Include/. A project adds JUCE before it calls jucekit_project. JUCE's own code is compiled once, into the plugin target, so JuceKitCoreHeaders
# carries JUCE's headers and no source.
#
# It also names the module's own tests. JUCEKIT_TEST_MAIN is the main of a test program that
# starts JUCE. JUCEKIT_CORE_TESTS and JUCEKIT_INTERFACE_TESTS are the test files: one project
# passes each list to a jucekit_test of its own, and JuceKit's root CMakeLists.txt builds both
# into JuceKit's own test program. The core tests import JUCE through JuceKit/JuceProcessor.h and
# build in a program without windows, and the interface tests import JuceKit/JuceInterface.h and
# belong in the program that tests the project's own windows.

if(NOT COMMAND juce_add_binary_data)
    message(FATAL_ERROR "JuceKit.Core uses JUCE: add JUCE before jucekit_project.")
endif()

juce_add_binary_data(KitUIFonts
        HEADER_NAME KitUIFonts.h
        NAMESPACE KitUIFonts
        SOURCES
        ${CMAKE_CURRENT_LIST_DIR}/Resources/Fonts/Geist-Regular.ttf
        ${CMAKE_CURRENT_LIST_DIR}/Resources/Fonts/Geist-SemiBold.ttf
        ${CMAKE_CURRENT_LIST_DIR}/Resources/Fonts/GeistMono-Regular.ttf
)

file(GLOB kitui_icons CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/Resources/Icons/*.svg)

juce_add_binary_data(KitUIIcons
        HEADER_NAME KitUIIcons.h
        NAMESPACE KitUIIcons
        SOURCES
        ${kitui_icons}
)

file(GLOB vterm_sources CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/../External/libvterm/src/*.c)

add_library(JuceKitVterm STATIC ${vterm_sources})
target_include_directories(JuceKitVterm PUBLIC ${CMAKE_CURRENT_LIST_DIR}/../External/libvterm/include)
set_target_properties(JuceKitVterm PROPERTIES C_STANDARD 99 POSITION_INDEPENDENT_CODE ON)

if(APPLE)
    add_library(JuceKitNativeWindows STATIC ${CMAKE_CURRENT_LIST_DIR}/NativeWindows.mm)
    target_include_directories(JuceKitNativeWindows PRIVATE ${CMAKE_CURRENT_LIST_DIR}/Include)
    target_link_libraries(JuceKitNativeWindows PUBLIC "-framework AppKit")
    set_target_properties(JuceKitNativeWindows PROPERTIES POSITION_INDEPENDENT_CODE ON)
else()
    add_library(JuceKitNativeWindows INTERFACE)
endif()

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH jucekit_root)
set(JUCEKIT_TEST_MAIN "${jucekit_root}/Tests/Support/JuceTestMain.cpp" CACHE INTERNAL "The main of a JUCE test program")
file(GLOB jucekit_core_test_files CONFIGURE_DEPENDS "${jucekit_root}/Tests/Core/*.cpp")
set(JUCEKIT_CORE_TESTS "${jucekit_core_test_files}" CACHE INTERNAL "JuceKit.Core's own test files")
file(GLOB jucekit_interface_test_files CONFIGURE_DEPENDS "${jucekit_root}/Tests/Interface/*.cpp")
set(JUCEKIT_INTERFACE_TESTS "${jucekit_interface_test_files}" CACHE INTERNAL "JuceKit.Core's own tests of its window components")

add_library(JuceKitCoreHeaders INTERFACE)
target_include_directories(JuceKitCoreHeaders INTERFACE ${JUCE_MODULES_DIR} ${CMAKE_CURRENT_LIST_DIR}/Include)

# HostTestPort is test machinery: only a Debug build outside Windows, or a release build configured
# with JUCEKIT_HOST_TEST_PORT_IN_RELEASE, opens its socket.
option(JUCEKIT_HOST_TEST_PORT_IN_RELEASE "Let HostTestPort, the local socket a test program uses to inspect and load the plugin's state inside a host, listen in release configurations" OFF)

set(host_test_port $<AND:$<NOT:$<PLATFORM_ID:Windows>>,$<OR:$<CONFIG:Debug>,$<BOOL:${JUCEKIT_HOST_TEST_PORT_IN_RELEASE}>>>)

add_library(JuceKitHostTestPort INTERFACE)
target_compile_definitions(JuceKitHostTestPort INTERFACE JUCEKIT_HOST_TEST_PORT=${host_test_port})
