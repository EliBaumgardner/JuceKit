export module JuceKit.Core:RecentPatches;

import "JuceKit/JuceProcessor.h";

/*
    RecentPatches keeps the list of recently opened or saved patch files. Saving a file again
    moves it to the front and removes the earlier entry, so one frequently saved file cannot fill
    the menu. The list omits files that have since been moved or deleted.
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
