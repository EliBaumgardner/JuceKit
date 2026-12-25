export module JuceKit.Core:UndoRedoPane;

import "JuceKit/JuceInterface.h";
import std;

import :ButtonPane;

/*
    UndoRedoPane gives the user two buttons for stepping backwards and forwards through an edit
    history. It follows the supplied undo manager, so a keyboard shortcut that undoes the last edit
    also changes which buttons are available.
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
