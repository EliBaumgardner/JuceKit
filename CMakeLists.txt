cmake_minimum_required(VERSION 3.22)

project(JuceKit VERSION 0.1.0)

if(PROJECT_IS_TOP_LEVEL)
    add_subdirectory(External/JUCE)
endif()

if(NOT COMMAND juce_add_binary_data)
    message(FATAL_ERROR "JuceKit is added after JUCE by the project that uses it")
endif()

juce_add_binary_data(JuceKitUIFonts
        HEADER_NAME JuceKitUIFonts.h
        NAMESPACE JuceKitUIFonts
        SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Fonts/Geist-Regular.ttf
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Fonts/Geist-SemiBold.ttf
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Fonts/GeistMono-Regular.ttf
)

juce_add_binary_data(JuceKitUIIcons
        HEADER_NAME JuceKitUIIcons.h
        NAMESPACE JuceKitUIIcons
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

add_library(JuceKitUI INTERFACE)

target_sources(JuceKitUI INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Menus/MenuFieldRow.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Canvas/GridMultiplier.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/OwnedWindows.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Theme/CustomLookAndFeel.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Theme/CustomLookAndFeelNodes.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Theme/CustomLookAndFeelArrows.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Theme/CustomLookAndFeelButtons.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Theme/CustomLookAndFeelOrnaments.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Theme/CustomLookAndFeelMenus.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Theme/IconLibrary.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Theme/CustomTextCaret.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Theme/InterfaceIdentifiers.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Buttons/IconButton.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Buttons/ButtonPane.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Buttons/ToggleSwitch.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Buttons/ValueSlider.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Menus/ContextMenu.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Menus/Dialog.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Menus/ItemSelector.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Menus/ColourSelector.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Menus/SettingsMenu.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/PopupWindow.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/PianoKeyboard.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/ScaledView.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/PanelResizer.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/LabelPanel.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/RowList.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Editors/CaptionLabel.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Editors/ValueEditor.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Editors/FileLabel.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Editors/FilePage.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Editors/LogConsoleView.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Editors/Formats/NumberFormat.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Editors/Formats/TextFormat.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Editors/Formats/DualIntFormat.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Editors/Formats/PitchFormat.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Editors/Formats/GreekLetterFormat.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Bars/Bar.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Bars/PathBar.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Bars/TabBar.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Bars/BottomDrawer.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Canvas/PanZoom.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Canvas/DynamicPort.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Canvas/CanvasIdentifiers.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Canvas/ArrowAnimation.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Canvas/FrameClock.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Canvas/CanvasNode.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Canvas/CanvasArrow.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Canvas/EditCanvas.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Canvas/NodeManager.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Canvas/ArrowManager.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Canvas/CanvasHitTester.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Canvas/CanvasTreeListener.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Canvas/NodeGestures.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Canvas/ArrowGestures.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Canvas/BoxSelectionGestures.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Canvas/CanvasController.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Terminal/TerminalEmulator.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Terminal/PtySession.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Terminal/TerminalSession.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/UI/Terminal/TerminalView.cpp
)

if (APPLE)
    target_sources(JuceKitUI INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/UI/OwnedWindows.mm)
else ()
    target_sources(JuceKitUI INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/UI/OwnedWindowsOther.cpp)
endif ()

file(GLOB JuceKitUIVtermSources CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/External/libvterm/src/*.c)

add_library(JuceKitUIVterm STATIC ${JuceKitUIVtermSources})
target_include_directories(JuceKitUIVterm PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/External/libvterm/include)
set_target_properties(JuceKitUIVterm PROPERTIES C_STANDARD 99 POSITION_INDEPENDENT_CODE ON)

target_include_directories(JuceKitUI INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(JuceKitUI INTERFACE cxx_std_20)
target_link_libraries(JuceKitUI INTERFACE juce::juce_gui_basics juce::juce_gui_extra JuceKitUIFonts JuceKitUIIcons JuceKitUIVterm)
