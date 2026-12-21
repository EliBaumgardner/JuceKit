# KitUI, JuceKit's component library: JUCE components, a look-and-feel and the fonts and icons
# they draw with. A project takes it with add_subdirectory(<JuceKit>/UI) after it has added JUCE,
# links KitUI, and includes its headers as <UI/...>. It needs nothing from JuceKit's build tooling
# in Tools/, and the tooling needs nothing from it. Built on its own (cmake -S UI), it adds the
# JUCE that JuceKit carries in External/JUCE.

cmake_minimum_required(VERSION 3.22)

project(KitUI VERSION 0.1.0)

cmake_path(GET CMAKE_CURRENT_SOURCE_DIR PARENT_PATH kitui_repository)

if(PROJECT_IS_TOP_LEVEL)
    add_subdirectory(${kitui_repository}/External/JUCE ${CMAKE_CURRENT_BINARY_DIR}/JUCE)
endif()

if(NOT COMMAND juce_add_binary_data)
    message(FATAL_ERROR "KitUI is added after JUCE by the project that uses it")
endif()

juce_add_binary_data(KitUIFonts
        HEADER_NAME KitUIFonts.h
        NAMESPACE KitUIFonts
        SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Fonts/Geist-Regular.ttf
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Fonts/Geist-SemiBold.ttf
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Fonts/GeistMono-Regular.ttf
)

juce_add_binary_data(KitUIIcons
        HEADER_NAME KitUIIcons.h
        NAMESPACE KitUIIcons
        SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Add.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Arrow.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/BoxDash.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/BoxDots.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/BrushHandle.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/BrushTip.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/ChevronDown.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/ChevronLeft.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/ChevronRight.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/ChevronUp.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Circle.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/CircledH.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Close.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Code.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/DashedBox.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Dot.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Eraser.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Eye.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Fork.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Import.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Link.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Metronome.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/More.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Outline.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Pause.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Pencil.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Play.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/QuaverHead.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/QuaverStem.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Redo.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Reload.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Remove.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Reset.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Ring.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/RoundedSquare.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Route.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Save.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Search.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Settings.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Sidebar.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/SkipBar.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/SkipTriangle.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Terminal.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Triangle.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Undo.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Upload.svg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Wave.svg
)

add_library(KitUI INTERFACE)

target_sources(KitUI INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/Menus/MenuFieldRow.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Canvas/GridMultiplier.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/OwnedWindows.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Theme/CustomLookAndFeel.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Theme/CustomLookAndFeelNodes.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Theme/CustomLookAndFeelArrows.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Theme/CustomLookAndFeelButtons.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Theme/CustomLookAndFeelOrnaments.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Theme/CustomLookAndFeelMenus.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Theme/IconLibrary.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Theme/CustomTextCaret.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Theme/InterfaceIdentifiers.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Buttons/IconButton.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Buttons/ButtonPane.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Buttons/ToggleSwitch.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Buttons/ValueSlider.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Menus/ContextMenu.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Menus/Dialog.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Menus/ItemSelector.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Menus/ColourSelector.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Menus/SettingsMenu.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/PopupWindow.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/PianoKeyboard.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/ScaledView.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/PanelResizer.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/LabelPanel.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/RowList.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Editors/CaptionLabel.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Editors/ValueEditor.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Editors/FileLabel.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Editors/FilePage.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Editors/LogConsoleView.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Editors/Formats/NumberFormat.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Editors/Formats/TextFormat.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Editors/Formats/DualIntFormat.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Editors/Formats/PitchFormat.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Editors/Formats/GreekLetterFormat.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Bars/Bar.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Bars/PathBar.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Bars/TabBar.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Bars/BottomDrawer.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Canvas/PanZoom.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Canvas/DynamicPort.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Canvas/CanvasIdentifiers.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Canvas/ArrowAnimation.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Canvas/FrameClock.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Canvas/CanvasNode.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Canvas/CanvasArrow.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Canvas/EditCanvas.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Canvas/NodeManager.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Canvas/ArrowManager.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Canvas/CanvasHitTester.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Canvas/CanvasTreeListener.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Canvas/NodeGestures.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Canvas/ArrowGestures.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Canvas/BoxSelectionGestures.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Canvas/CanvasController.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Terminal/TerminalEmulator.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Terminal/PtySession.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Terminal/TerminalSession.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Terminal/TerminalView.cpp
)

if (APPLE)
    target_sources(KitUI INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/OwnedWindows.mm)
else ()
    target_sources(KitUI INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/OwnedWindowsOther.cpp)
endif ()

file(GLOB KitUIVtermSources CONFIGURE_DEPENDS ${kitui_repository}/External/libvterm/src/*.c)

add_library(KitUIVterm STATIC ${KitUIVtermSources})
target_include_directories(KitUIVterm PUBLIC ${kitui_repository}/External/libvterm/include)
set_target_properties(KitUIVterm PROPERTIES C_STANDARD 99 POSITION_INDEPENDENT_CODE ON)

target_include_directories(KitUI INTERFACE ${kitui_repository})
target_compile_features(KitUI INTERFACE cxx_std_20)
target_link_libraries(KitUI INTERFACE juce::juce_gui_basics juce::juce_gui_extra KitUIFonts KitUIIcons KitUIVterm)
