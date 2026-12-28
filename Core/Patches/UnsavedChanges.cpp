module JuceKit.Core;

namespace JuceKit
{

const juce::Identifier UnsavedChanges::parameterType {"PARAM"};

void UnsavedChanges::setHasChanges(bool changed)
{
    const bool hadChanges = hasChanges.exchange(changed);

    if (record.isValid()) {
        record.setProperty(PatchIdentifiers::EditedSinceSave, changed, nullptr);
    }

    if (changed || hadChanges) {
        sendChangeMessage();
    }
}

void UnsavedChanges::valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& property)
{
    if (std::ranges::contains(ignoredProperties, property)) {
        return;
    }

    if (tree.hasType(parameterType) && hasChanges.load()) {
        return;
    }

    setHasChanges(true);
}

void UnsavedChanges::valueTreeChildAdded(juce::ValueTree&, juce::ValueTree&)
{
    setHasChanges(true);
}

void UnsavedChanges::valueTreeChildRemoved(juce::ValueTree&, juce::ValueTree&, int)
{
    setHasChanges(true);
}

void UnsavedChanges::valueTreeChildOrderChanged(juce::ValueTree&, int, int)
{
    setHasChanges(true);
}

}
