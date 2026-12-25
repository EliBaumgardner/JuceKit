# KitUI

KitUI is a library of interface pieces for [JUCE](https://juce.com) apps and plugins: buttons, bars, menus, dialogs, value editors, a code editor, a terminal, a piano keyboard and a node canvas. They share one look, because one class, `CustomLookAndFeel`, draws all of them with KitUI's own fonts and icons. In JUCE, a look-and-feel is the object a component asks to paint it.

KitUI is part of the module `JuceKit.Core`, which also holds the parts a processor uses, in namespace `JuceKit`. It needs JUCE, JuceKit's build tools and Clang 23 or later.

## Add it to a project

[A plugin with JuceKit.Core](../README.md#a-plugin-with-jucekitcore) in the README shows the lines `JuceKit.json` and `CMakeLists.txt` need. A file then takes every component with one import:

```cpp
import "JuceKit/JuceInterface.h";
import JuceKit.Core;
```

- `jucekit_project` builds the module inside your project, with your plugin's JUCE settings, so there is nothing to compile or link by hand.
- It also builds three small libraries once: `KitUIFonts` (the Geist fonts), `KitUIIcons` (the SVG icons) and `JuceKitVterm` ([libvterm](https://www.leonerd.org.uk/code/libvterm/), the terminal emulator the terminal component uses).

## Rules for using it

- Everything is in `namespace KitUI`. Write the full name at each use (`KitUI::Theme`), not `using namespace KitUI`.
- Give your main window one `KitUI::CustomLookAndFeel`. Every component inside the window then draws with it, and `KitUI::CustomLookAndFeel::get(*this)` returns it from any component already placed in the window. A popup is a separate window, so it sets its own. A debug build stops in `get` when the component's look-and-feel is another class, which is what happens when it is asked before the component has a parent.
- `SettingsMenu` saves the theme colour and the interface zoom under the names listed in `JuceKit::InterfaceIdentifiers`.

## What it holds

Each `.cppm` file starts with a comment that describes the class in full.

### Theme (`Theme/`)

| Class | What it does |
|---|---|
| `Theme` | the colours, sizes and fonts every component reads |
| `CustomLookAndFeel` | draws every surface: buttons, menus, scrollbars, icons, and the canvas's nodes and arrows. It draws from records, so it names no component class. |
| `Visuals` | plain records of what to draw (a button's state, a slider's value, a node's colour and rings, an arrow's shape), which a component fills in and hands to the look-and-feel |
| `FrostedGlass` | the blurred, tinted copy of what lies behind a bar or menu. The look-and-feel owns one, `frostedGlass`, and a surface calls its `draw`; it repaints only the tiles whose backdrop changed. |
| `Icon`, `IconLibrary` | the icons as layered glyphs, built once from `Resources/Icons`; a button can name its icon before it has a parent |
| `CustomTextCaret` | the text cursor, drawn in the theme's style |

### Buttons (`Buttons/`)

`IconButton` (a button drawn as an icon), `ToggleSwitch`, `ValueSlider`, `ButtonPane`, a row or grid of icon buttons where pressing one can select it alone, and `UndoRedoPane`, the two buttons that step through an undo history and dim when there is nothing to do.

### Bars (`Bars/`)

| Class | What it does |
|---|---|
| `Bar` | a horizontal or vertical strip of controls, laid out in groups from its start and its end with a divider between groups; it can mark the selected one of its icons |
| `TabBar` | a row of named tabs, each with a close button |
| `PathBar` | a path, such as a folder path, shown as segments with separators |
| `BottomDrawer` | a drawer along the bottom of a window, as in a code editor: tabs and a status line, with the chosen tab's pane above them while open; its top edge is dragged to resize it |
| `PatchControls` | names, saves and opens patches, and asks before unsaved changes are left |

### Menus and dialogs (`Menus/`)

| Class | What it does |
|---|---|
| `ContextMenu` | a right-click or drop-down menu of actions, ticked toggles, embedded components, separators and submenus; live toggles change without closing the menu |
| `Dialog` | a modal prompt inside the window: a title, a message and a row of choices over a dimmed window; `showNotice` and `confirm` are the two usual ones in a single call |
| `ItemSelector` | a drop-down that shows the chosen item and opens a menu of the others; the application gives its `button` a tooltip |
| `ColourPicker` | picks a colour |
| `PropertyPanel` | a list of settings, each a caption with its control beside it, with dividers between them; a hidden row closes its space |
| `SettingsMenu` | a menu of captioned rows that starts with the theme colour and the interface zoom; an application adds its own rows |
| `MenuFieldRow` | a labelled number field inside a menu; scrolling steps its value |

### Editors (`Editors/`)

| Class | What it does |
|---|---|
| `ValueEditor` | edits one `ValueTree` property in a chosen format, or a number in a `NumberRange`; the formats in `Formats/` are number, text, pitch, a pair of integers and Greek letters |
| `LabeledEditor`, `CaptionLabel` | an editor with its label, and a small label for captions |
| `FilePage` | a code editor for one file |
| `FileLabel` | a file's name in an editable field, with a remove button |
| `LogConsoleView` | a scrolling log, one line per entry, coloured by severity; a line can run an action when clicked |

### Node canvas (`Canvas/`)

A canvas of nodes joined by arrows, which the user draws and edits with the mouse.

- The application describes its data through `CanvasDocument`: the nodes, as a JUCE `ValueTree` (a tree of named values) laid out with the names in `JuceKit::CanvasIdentifiers`, and the edits the canvas may make to it.
- `EditCanvas` shows the document. Its nodes and arrows are the application's own classes, derived from `CanvasNode` and `CanvasArrow`. `NodeManager` and `ArrowManager` own them, and `CanvasTreeListener` turns each change to the document into a redraw. The canvas knows nothing of hidden nodes: an application that hides some keeps that state in its own node class and shows or hides each arrow in `EditCanvas::prepareArrow`, which runs after an arrow is added and before it is first placed.
- `CanvasController` receives every mouse event and routes it to `NodeGestures` (create, move and connect nodes), `ArrowGestures` (draw, move and remove arrows) or `BoxSelectionGestures` (select by dragging a box). `CanvasHitTester` finds what is under a point.
- `DynamicPort` pans the canvas by dragging and scrolling and zooms it by pinching, from 0.1x to 5x; `PanZoom` holds that position and zoom. `GridMultiplier` follows the grid spacing setting. `FrameClock` and `ArrowAnimation` run the animations from one display-frame clock.

### Terminal (`Terminal/`)

A terminal inside a component. `PtySession` runs a shell, `TerminalEmulator` turns its output into a screen of characters with libvterm, `TerminalSession` joins the two, and `TerminalView` draws the screen and sends it the keys typed.

### Other components (`Core/`)

| Class | What it does |
|---|---|
| `PopupWindow`, `PopupWindowLauncher` | a separate window holding one component, and the object that opens it and brings it back to the front |
| `OwnedWindows` | keeps pop-up windows in front of the window they belong to (a native child window on macOS) |
| `PanelResizer` | a grip on a panel's edge that the user drags to resize it; it keeps the panel's size and the limits it is held to |
| `drawnCursor` | makes a mouse cursor from a drawing |
| `findComponent` | finds the first component of a class inside another, for tests of windows |
| `ScaledView` | shows a component at the interface zoom saved in the settings, from 1x to 2x |
| `LabelPanel` | a column of `FileLabel`s that the user reorders by dragging |
| `RowList` | a list of rows with icons, details, badges and indents, for lists and trees |
| `PianoKeyboard` | a piano keyboard in the theme's style, with hover, pressed, selected and mapped-key states |

## What the processor uses

These are in namespace `JuceKit` and need no window.

| Folder | What it holds |
|---|---|
| `Realtime/` | `CommandFifo`, a queue between two threads, and `SnapshotPublisher`, which hands the audio thread data the message thread builds |
| `Background/` | `JobQueue`, which does slow work on one background thread, and `LatestJob`, which reports only the newest result |
| `State/` | `StateCopy`, for saving from a thread that may not read the live state; `Edit`, which says how a change is undone; `TreeWatcher`, a listener that removes itself; `CanvasTree`, which reads and changes the tree of nodes a canvas shows, with the names of that tree in `CanvasIdentifiers`; `InterfaceIdentifiers`, the keys the window's settings are saved under; `SymbolStroke`, one pen stroke of a saved drawing |
| `Patches/` | `PatchFiles`, `RecentPatches`, `UnsavedChanges` and `PatchStore`, which the processor implements |
| `Testing/` | `HostTestPort`, for checking the plugin inside a host, and `MessageLoop` and `TemporaryFolder` for tests |

A processor should not use the components. The layer check keeps it off them: deny it `"KitUI::"` in `JuceKit.json`. Nothing a processor needs is in that namespace, and JuceKit's own layer rules hold these folders to the same line.
