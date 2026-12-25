module JuceKit.Core;

namespace KitUI
{

UndoRedoPane::UndoRedoPane(juce::UndoManager& undoManager)
    : undoManager(undoManager),
      undoButton (addButton(IconLibrary::get().undo, "Undo", [&undoManager]() { undoManager.undo(); })),
      redoButton (addButton(IconLibrary::get().redo, "Redo", [&undoManager]() { undoManager.redo(); }))
{
    look = Look::Flat;

    undoManager.addChangeListener(this);

    changeListenerCallback(&undoManager);
}

UndoRedoPane::~UndoRedoPane()
{
    undoManager.removeChangeListener(this);
}

void UndoRedoPane::changeListenerCallback(juce::ChangeBroadcaster*)
{
    undoButton.setEnabled(undoManager.canUndo());
    redoButton.setEnabled(undoManager.canRedo());
}

}
