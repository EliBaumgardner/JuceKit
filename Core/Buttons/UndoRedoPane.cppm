export module JuceKit.Core:UndoRedoPane;

import "JuceKit/JuceInterface.h";
import std;

import :ButtonPane;

/*
    UndoRedoPane lets the user undo or repeat an edit. A keyboard shortcut can change the history
    without a button click. The pane listens to the document's undo manager so each button becomes
    unavailable when there is nothing left to undo or redo.
*/

export namespace KitUI
{

class UndoRedoPane : public ButtonPane, private juce::ChangeListener
{
public:

    explicit UndoRedoPane(juce::UndoManager& undoManager);
    ~UndoRedoPane() override;

private:

    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

    juce::UndoManager& undoManager;

    IconButton& undoButton;
    IconButton& redoButton;
};

}
