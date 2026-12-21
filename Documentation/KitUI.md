# KitUI

KitUI is a library of [JUCE](https://juce.com) components, with the look-and-feel that draws them and the fonts and icons they use. It needs JUCE and a C++20 compiler, and nothing from JuceKit's tools.

## Adding it to a project

Add JUCE first, then KitUI, and link it:

```cmake
add_subdirectory(JUCE)
add_subdirectory(path/to/JuceKit/UI ${CMAKE_CURRENT_BINARY_DIR}/KitUI)
target_link_libraries(MyApp PRIVATE KitUI)
```

KitUI is an interface library: its sources compile inside the target that links it, with that target's JUCE settings. It links `juce_gui_basics` and `juce_gui_extra` itself. Headers are included from the repository root: `#include <UI/Theme/CustomLookAndFeel.h>`.

Three more targets come with it, built once each:

- `KitUIFonts`: the Geist and Geist Mono fonts from `Resources/Fonts`.
- `KitUIIcons`: the SVG icons from `Resources/Icons`.
- `KitUIVterm`: [libvterm](https://www.leonerd.org.uk/code/libvterm/), the terminal emulator `Terminal/` uses, from `External/libvterm`.

`cmake -S UI -B <build folder>` configures KitUI on its own, with the JUCE in `External/JUCE`. That builds these three targets only; the components compile in the project that links KitUI.

## Rules for using it

- Everything is in `namespace KitUI`. Write the name at each use (`KitUI::Theme`), not `using namespace KitUI`.
- Set one `KitUI::CustomLookAndFeel` on the top-level window. Its children inherit it, so `KitUI::CustomLookAndFeel::get(*this)` works in any component that has a parent. A popup sets its own.
- The settings components save their values under the keys in `InterfaceIdentifiers`.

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

- The application describes its data through `CanvasDocument`: a `ValueTree` of nodes, using the names in `CanvasIdentifiers`, and the edits the canvas may make to it.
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
