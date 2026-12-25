export module JuceKit.Core:UnsavedChanges;

import "JuceKit/JuceProcessor.h";
import std;

/*
    UnsavedChanges tracks whether edits to a document need saving. The application can exclude
    properties that record temporary choices, such as which item is selected. Those changes alone
    then leave the Save button and the prompt to save untouched.
*/

export namespace JuceKit
{

class UnsavedChanges : public juce::ValueTree::Listener, public juce::ChangeBroadcaster
{
public:

    void setHasChanges(bool changed);

    void valueTreePropertyChanged  (juce::ValueTree& tree, const juce::Identifier& property)    override;
    void valueTreeChildAdded       (juce::ValueTree& parent, juce::ValueTree& child)            override;
    void valueTreeChildRemoved     (juce::ValueTree& parent, juce::ValueTree& child, int index) override;
    void valueTreeChildOrderChanged(juce::ValueTree& parent, int oldIndex, int newIndex)        override;

    std::atomic<bool> hasChanges { false };

    std::vector<juce::Identifier> ignoredProperties;

private:

    static const juce::Identifier parameterType;
};

}
