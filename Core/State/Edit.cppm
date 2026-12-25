export module JuceKit.Core:Edit;

import "JuceKit/JuceProcessor.h";

/*
    Edit tells the undo manager which changes the user should be able to reverse in one step. A
    drag can start with Edit::begin and use Edit::join for the changes that follow. Starting a new
    step at every mouse position would make undo retrace the drag pixel by pixel. Edit::untracked
    makes changes such as loading a file without adding them to the undo history.
*/

export namespace JuceKit
{

class Edit
{
public:

    static Edit begin(juce::UndoManager& undoManager, const juce::String& name = {});
    static Edit join (juce::UndoManager& undoManager);

    operator juce::UndoManager*() const { return undoManager; }

    static const Edit untracked;

private:

    explicit constexpr Edit(juce::UndoManager* undoManager) : undoManager(undoManager) {}

    juce::UndoManager* undoManager;
};

}
