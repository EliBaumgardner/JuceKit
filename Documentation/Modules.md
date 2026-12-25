# JuceKit modules

## JuceKit.Core

A plugin imports `JuceKit.Core` to share both window components and services that must keep working after the window closes. The module has two namespaces. A patch illustrates the boundary.

- `KitUI::PatchControls` shows the name and asks the user what to do with unsaved work. Closing the window destroys the controls.
- `JuceKit::PatchFiles` remembers the file associated with the instance. The processor implements `JuceKit::PatchStore` to read and write its document. The host can still restore that document before opening a window.

The same separation applies to a graph. `KitUI::EditCanvas` displays nodes and arrows while `JuceKit::CanvasTree` reads the stored graph without a display. The [KitUI guide](KitUI.md) traces a gesture across that boundary and describes the background and playback services.

### Use it

List `JuceKit.Core` in your project's `JuceKit.json`, without a folder, and in the `"uses"` of each module that imports it. See [A plugin with JuceKit.Core](../README.md#a-plugin-with-jucekitcore) for the full setup.

`jucekit_project` builds the module inside your project, with your project's own settings. It therefore sees the same JUCE configuration as the plugin it is linked into. Its library is named `JuceKitCore`.

The module depends on the standard library and external header units, including JUCE. It imports no application module.

### Add a part to it

Write the class in the folder of `Core/` it belongs to. Start its `.cppm` with `export module JuceKit.Core:<Class>;`, and its `.cpp` with `module JuceKit.Core;`. The next build finds both.

No file declares the module as a whole, because the build writes that one. [Writing module files](Tools.md#writing-module-files) explains how.

When what the module is for changes, update this page. When a part is added, add it to the [KitUI guide](KitUI.md).
