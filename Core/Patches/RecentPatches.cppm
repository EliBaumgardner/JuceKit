export module JuceKit.Core:RecentPatches;

import "JuceKit/JuceProcessor.h";

/*
    RecentPatches maintains the list of files the user can reopen from the patch menu. Opening or
    saving a patch again moves its single entry to the front. Files that are no longer at their
    recorded paths drop out of the menu.
*/

export namespace JuceKit
{

class RecentPatches
{
public:

    [[nodiscard]] juce::Array<juce::File> files() const;

    void record(const juce::File& patchFile) const;

    static constexpr int maximumPatchCount = 6;

    juce::File listFile;
};

}
