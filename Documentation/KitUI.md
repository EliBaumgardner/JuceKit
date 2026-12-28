# KitUI

KitUI gives a JUCE application windows, controls and an editable node graph. The application decides what an edit means. KitUI handles how the user makes it and how the result looks. For example, a canvas can recognise an arrow dropped on a node, but only the application knows whether those nodes may connect.

The window components live in the `KitUI` namespace of `JuceKit.Core`. The same module provides [processor services](#what-the-processor-uses) in the `JuceKit` namespace. An application can load a patch and start playback with no window open.

## Add it to a project

[A plugin with JuceKit.Core](../README.md#a-plugin-with-jucekitcore) in the README shows the lines `JuceKit.json` and `CMakeLists.txt` need. Import the JUCE window declarations and the JuceKit module in files that use both.

```cpp
import "JuceKit/JuceInterface.h";
import JuceKit.Core;
```

- `jucekit_project` builds the module inside your project, with your plugin's JUCE settings, so there is nothing to compile or link by hand.
- It also builds three small libraries once: `KitUIFonts` (the Geist fonts), `KitUIIcons` (the SVG icons) and `JuceKitVterm` ([libvterm](https://www.leonerd.org.uk/code/libvterm/), the terminal emulator the terminal component uses).

## Connecting controls to a window

Install a `KitUI::CustomLookAndFeel` on the main window before its children ask for a theme. JUCE looks up a component's parents to find the renderer. A control constructed before it has a parent can still use a shared icon, but it must wait to measure text with the window's fonts.

Use a `ScaledView` around the content that should zoom together. Open a `PopupWindow` from a component inside that view. The popup has its own window and takes its interface settings from the originating view.

## What it holds

### Editing a value

A `ValueEditor` handles interaction with a field. Its `ValueFormat` translates between the stored value and the text the user edits. For example, a duration can display a unit even when the user only types the number. Change the format to introduce a new representation. Change the editor to alter how a drag or keystroke affects the field.

Bind the editor to a document property when changes made elsewhere should appear in the field. Supply the same undo manager as the rest of the document when a field edit belongs in that history.

### Theme (`Theme/`)

| Class | What it does |
|---|---|
| `Theme` | the colours, sizes and fonts every component reads |
| `CustomLookAndFeel` | applies the theme to controls and graph elements using descriptions supplied by the components |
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
| `ColourSelector` | lets the user choose a colour, store it as a preset or recall a saved colour |
| `PropertyPanel` | a list of settings, each a caption with its control beside it, with dividers between them; a hidden row closes its space |
| `SettingsMenu` | edits the theme colour and interface zoom, rejecting a zoom level that would put part of the smallest window off screen |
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

A graph edit travels from the pointer to the document and back to the display. Follow a drag of a connected arrowhead.

1. `CanvasHitTester` finds the arrowhead under the pointer. `CanvasController` recognises that moving this end of the arrow means moving its destination node. A free tip would instead go to `ArrowGestures`, which can redirect the arrow without moving any node.
2. `NodeGestures` works out the position and asks the application's `CanvasDocument` to move the node. The document owns the rules for changing the graph and supplies the undo history.
3. `CanvasTreeListener` records the position change in the document's JUCE value tree. `EditCanvas` applies the change to the view. `NodeManager` finds the displayed node by ID and `ArrowManager` refreshes the arrows attached to it. Undo can follow this same route back to the screen.

The application supplies the node and arrow components. It can also choose when to begin a rectangle selection using `BoxSelectionGestures`. The helper tests the centres of visible nodes when the user releases the mouse.

Panning and zooming leave the saved positions alone. `PanZoom` calculates the view transform and `DynamicPort` applies it to child components. A grid painted on the canvas itself must use the same transform. `GridMultiplier` changes the underlying spacing at which nodes snap.

### Terminal (`Terminal/`)

Keep the `TerminalSession` alive for as long as the program should run. A `TerminalView` can disappear when the user closes a panel and later display the same session.

`PtySession` runs the program and reads its output. The session brings that output to the message thread in batches. `TerminalEmulator` interprets terminal commands such as moving the cursor back to replace a line. The view draws the resulting screen and forwards keystrokes to the program.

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

These services live in the `JuceKit` namespace and work with the editor closed. Choose according to what must survive a change.

### A command, a snapshot or a saved document

- Use [CommandFifo](../Core/Realtime/CommandFifo.cppm) when the receiver must process individual events in order, such as requests to play successive sounds. A full queue rejects a new event. Decide what the sender should do if that event cannot be lost.
- Use [SnapshotPublisher](../Core/Realtime/SnapshotPublisher.cppm) when an audio block needs a consistent version of a whole data set. Build the replacement on the message thread and leave its contents unchanged after publishing. A block already using the old version can finish before that version is released.
- Use [StateCopy](../Core/State/StateCopy.cppm) when a host can ask another thread to save an editable document. The message thread prepares a copy. A saving thread may wait briefly for a refresh, so keep this path out of the audio callback.

### Replacing a background request

[JobQueue](../Core/Background/JobQueue.cppm) runs tasks one at a time. [LatestJob](../Core/Background/LatestJob.cppm) decides which result still matters. If a user selects a second folder during analysis, the first task may still be running. The caller can discard its interest in that task immediately. The worker can then stop early and only the current request can update the document.

### Saving and undoing edits

The application implements `PatchStore` to interpret its own file format. `PatchFiles` manages the destination, `RecentPatches` supplies the reopen menu and `UnsavedChanges` tells the controls when to prompt before switching files. A failed save must leave the current work available. The patch keeps a version of the file contents it last read or wrote. A save that finds other contents in the file returns `ChangedOnDisk`, and the controls ask whether to replace them or save under another name.

`Edit` groups document changes into undo steps. `TreeWatcher` connects a listener to a value tree for a defined lifetime. `CanvasTree` reads and edits graph data using the names in `CanvasIdentifiers`. `InterfaceIdentifiers` names saved preferences and palette entries. `SymbolStroke` describes a pen stroke independently of the size at which it is drawn.

### Testing

Use `TemporaryFolder` to isolate files and `MessageLoop` to wait for work driven by JUCE timers. `HostTestPort` lets a local test inspect a running plugin and load state inside a host. See [Testing JuceKit.Core](Tools.md#testing-jucekitcore) for the test build.

A processor can import the shared module while its layer rules in `JuceKit.json` deny `KitUI::`. JuceKit applies the same restriction to its own processor services.
