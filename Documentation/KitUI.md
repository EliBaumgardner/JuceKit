# KitUI

KitUI is a library of interface pieces for [JUCE](https://juce.com) apps and plugins: buttons, bars, menus, dialogs, value editors, a code editor, a terminal, a piano keyboard and a node canvas. They share one look, because one class, `CustomLookAndFeel`, draws all of them with KitUI's own fonts and icons. In JUCE, a look-and-feel is the object a component asks to paint it.

It needs JUCE, CMake 3.22 or later and a C++20 compiler. It does not need JuceKit's tools.

## Add it to a project

In your `CMakeLists.txt`, add JUCE, then KitUI, then link KitUI to your app or plugin. `MyApp` stands for the target you made with `juce_add_gui_app` or `juce_add_plugin`:

```cmake
project(MyApp LANGUAGES C CXX)

add_subdirectory(External/JuceKit/External/JUCE)
add_subdirectory(External/JuceKit/UI)

juce_add_gui_app(MyApp VERSION 1.0)
target_sources(MyApp PRIVATE Source/Main.cpp)
target_link_libraries(MyApp PRIVATE KitUI)
```

- The `project` line must turn on C as well as C++, because parts of JUCE and the terminal library are written in C. `project(MyApp)`, with no `LANGUAGES`, turns on both.
- Linking KitUI compiles its files as part of your app, with your app's JUCE settings, and adds JUCE's `juce_gui_basics` and `juce_gui_extra` modules.
- It also builds three small libraries once: `KitUIFonts` (the Geist fonts), `KitUIIcons` (the SVG icons) and `KitUIVterm` ([libvterm](https://www.leonerd.org.uk/code/libvterm/), the terminal emulator the terminal component uses).

In your code, include KitUI's headers by their path inside the JuceKit folder: `#include <UI/Theme/CustomLookAndFeel.h>`.

To check that KitUI builds on its own, run `cmake -S UI -B build/KitUI` and `cmake --build build/KitUI` in the JuceKit folder. This uses the JUCE in `External/JUCE` and builds only the three small libraries, because the components are compiled inside the app that links KitUI.

## Rules for using it

- Everything is in `namespace KitUI`. Write the full name at each use (`KitUI::Theme`), not `using namespace KitUI`.
- Give your main window one `KitUI::CustomLookAndFeel`. Every component inside the window then draws with it, and `KitUI::CustomLookAndFeel::get(*this)` returns it from any component already placed in the window. A popup is a separate window, so it sets its own.
- `SettingsMenu` saves the theme colour and the interface zoom under the names listed in `InterfaceIdentifiers`.

## What it holds

Each header starts with a comment that describes the class in full.

### Theme (`Theme/`)

| Class | What it does |
|---|---|
| `Theme` | the colours, sizes and fonts every component reads |
| `CustomLookAndFeel` | draws every surface: buttons, menus, scrollbars, icons, and the canvas's nodes and arrows |
| `Visuals` | plain records of what to draw (a node's colour and rings, an arrow's shape), which a component fills in and hands to the look-and-feel |
| `Icon`, `IconLibrary` | the icons as layered glyphs, built once from `Resources/Icons`; a button can name its icon before it has a parent |
| `InterfaceIdentifiers` | the keys the settings are saved under |
| `CustomTextCaret` | the text cursor, drawn in the theme's style |

### Buttons (`Buttons/`)

`IconButton` (a button drawn as an icon), `ToggleSwitch`, `ValueSlider`, and `ButtonPane`, a row or grid of icon buttons where pressing one can select it alone.

### Bars (`Bars/`)

| Class | What it does |
|---|---|
| `Bar` | a horizontal or vertical strip of controls, laid out in groups from its start and its end |
| `TabBar` | a row of named tabs, each with a close button |
| `PathBar` | a path, such as a folder path, shown as segments with separators |
| `BottomDrawer` | a drawer along the bottom of a window, as in a code editor: tabs and a status line, with the chosen tab's pane above them while open; its top edge is dragged to resize it |

### Menus and dialogs (`Menus/`)

| Class | What it does |
|---|---|
| `ContextMenu` | a right-click or drop-down menu of actions, ticked toggles, embedded components, separators and submenus; live toggles change without closing the menu |
| `Dialog` | a modal prompt inside the window: a title, a message and a row of choices over a dimmed window |
| `ItemSelector` | a drop-down that shows the chosen item and opens a menu of the others |
| `ColourPicker` | picks a colour |
| `SettingsMenu` | a menu of captioned rows that starts with the theme colour and the interface zoom; an application adds its own rows |
| `MenuFieldRow` | a labelled number field inside a menu; scrolling steps its value |

### Editors (`Editors/`)

| Class | What it does |
|---|---|
| `ValueEditor` | edits one `ValueTree` property in a chosen format; the formats in `Formats/` are number, text, pitch, a pair of integers and Greek letters |
| `LabeledEditor`, `CaptionLabel` | an editor with its label, and a small label for captions |
| `FilePage` | a code editor for one file |
| `FileLabel` | a file's name in an editable field, with a remove button |
| `LogConsoleView` | a scrolling log, one line per entry, coloured by severity; a line can run an action when clicked |

### Node canvas (`Canvas/`)

A canvas of nodes joined by arrows, which the user draws and edits with the mouse.

- The application describes its data through `CanvasDocument`: the nodes, as a JUCE `ValueTree` (a tree of named values) laid out with the names in `CanvasIdentifiers`, and the edits the canvas may make to it.
- `EditCanvas` shows the document. Its nodes and arrows are the application's own classes, derived from `CanvasNode` and `CanvasArrow`. `NodeManager` and `ArrowManager` own them, and `CanvasTreeListener` turns each change to the document into a redraw.
- `CanvasController` receives every mouse event and routes it to `NodeGestures` (create, move and connect nodes), `ArrowGestures` (draw, move and remove arrows) or `BoxSelectionGestures` (select by dragging a box). `CanvasHitTester` finds what is under a point.
- `DynamicPort` pans the canvas by dragging and scrolling and zooms it by pinching, from 0.1x to 5x; `PanZoom` holds that position and zoom. `GridMultiplier` follows the grid spacing setting. `FrameClock` and `ArrowAnimation` run the animations from one display-frame clock.

### Terminal (`Terminal/`)

A terminal inside a component. `PtySession` runs a shell, `TerminalEmulator` turns its output into a screen of characters with libvterm, `TerminalSession` joins the two, and `TerminalView` draws the screen and sends it the keys typed.

### Other components (`UI/`)

| Class | What it does |
|---|---|
| `PopupWindow`, `PopupWindowLauncher` | a separate window holding one component, and the object that opens it and brings it back to the front |
| `OwnedWindows` | keeps pop-up windows in front of the window they belong to (a native child window on macOS) |
| `PanelResizer` | a grip on a panel's edge that the user drags to resize it |
| `ScaledView` | shows a component at the interface zoom saved in the settings, from 1x to 2x |
| `LabelPanel` | a column of `FileLabel`s that the user reorders by dragging |
| `RowList` | a list of rows with icons, details, badges and indents, for lists and trees |
| `PianoKeyboard` | a piano keyboard in the theme's style, with hover, pressed, selected and mapped-key states |
