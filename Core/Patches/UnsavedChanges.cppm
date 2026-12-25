export module JuceKit.Core:UnsavedChanges;

import "JuceKit/JuceProcessor.h";
import std;

/*
    UnsavedChanges tracks whether the plugin has edits to save. A document can also record which
    item the user selected. Adding that property to ignoredProperties prevents a change of
    selection from prompting the user to save. The music application already tracks automated
    controls, so repeated changes to those controls need no extra notice once the plugin has
    unsaved edits.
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
