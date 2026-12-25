module JuceKit.Core;

namespace JuceKit
{

constinit const Edit Edit::untracked { nullptr };

Edit Edit::begin(juce::UndoManager& undoManager, const juce::String& name)
{
    undoManager.beginNewTransaction(name);

    return Edit(&undoManager);
}

Edit Edit::join(juce::UndoManager& undoManager)
{
    return Edit(&undoManager);
}

}
