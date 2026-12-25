# Modules

JuceKit gives your plugin one C++20 module, `JuceKit.Core`. A module is a folder of classes that other code uses with one line, `import JuceKit.Core;`.

## JuceKit.Core

`JuceKit.Core` is everything JuceKit gives a plugin's own code. Its folder is `Core/`. It has two namespaces, and each says which side of the plugin a part is for:

| Namespace | For | Holds |
|---|---|---|
| `KitUI` | the window | buttons, bars, menus, editors, patch controls, the node canvas, the terminal, and the look-and-feel that draws them |
| `JuceKit` | the processor, which works without a window | queues and snapshots between the audio thread and the others, background jobs, patch files, undoable edits, and saving the state from any thread |

The [KitUI guide](KitUI.md) lists the parts in both.

### Use it

List `JuceKit.Core` in your project's `JuceKit.json`, without a folder, and in the `"uses"` of each module that imports it. The README's section *A plugin with JuceKit.Core* shows the whole setup.

`jucekit_project` builds the module inside your project, with your project's own settings. It therefore sees the same JUCE configuration as the plugin it is linked into. Its library is named `JuceKitCore`.

`JuceKit.Core` imports no other module except the standard library.

### Add a part to it

Write the class in the folder of `Core/` it belongs to. Start its `.cppm` with `export module JuceKit.Core:<Class>;`, and its `.cpp` with `module JuceKit.Core;`. The next build finds both.

No file declares the module as a whole, because the build writes that one. [Writing module files](Tools.md#writing-module-files) explains how.

When what the module is for changes, update this page. When a part is added, add it to the [KitUI guide](KitUI.md).
