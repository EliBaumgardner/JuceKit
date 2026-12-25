export module JuceKit.Core:Edit;

import "JuceKit/JuceProcessor.h";

/*
    Edit tells a document change where it belongs in the undo history. A drag can start a new undo
    step and subsequent moves can join it, so one undo reverses the whole drag. Loading a document
    can bypass the history altogether.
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
