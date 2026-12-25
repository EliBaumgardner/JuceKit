export module JuceKit.Core:PatchFiles;

import "JuceKit/JuceProcessor.h";
import std;

import :PatchIdentifiers;
import :RecentPatches;
import :TreeWatcher;
import :UnsavedChanges;

/*
    PatchFiles records where the plugin will save its current patch. Opening a song can load two
    copies of the plugin that both remember the same file. If one copy has already claimed that
    path, restore gives the other an unused untitled name so their next saves cannot overwrite one
    another.
*/

export namespace JuceKit
{

class PatchFiles : private juce::ValueTree::Listener
{
public:

    enum class SharedFiles;

    PatchFiles(const juce::String& pluginName, const juce::String& patchExtension, SharedFiles sharedFiles);
    ~PatchFiles() override;

    [[nodiscard]] juce::File claimUntitledPatch() const;
    [[nodiscard]] juce::File currentFile       () const;

    [[nodiscard]] bool isOpenElsewhere(const juce::File& patchFile) const;
    [[nodiscard]] bool write          (const juce::MemoryBlock& state);

    void restore           (const juce::ValueTree& restoredPatch);
    void startUntitledPatch();
    void setCurrentFile    (const juce::File& patchFile);

    enum class SharedFiles
    {
        Allowed,
        Refused
    };

    static juce::File musicFolder;
    static juce::File applicationSupport;

    const juce::String pluginName;
    const juce::String patchExtension;

    juce::File userFolder     { musicFolder.getChildFile(pluginName) };
    juce::File patchFolder    { userFolder.getChildFile("Patches") };
    juce::File settingsFolder { applicationSupport.getChildFile(pluginName) };

    RecentPatches  recentPatches;
    UnsavedChanges unsavedChanges;

    juce::ValueTree patch { PatchIdentifiers::Patch };

private:

    void valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& property) override;

    [[nodiscard]] bool isClaimedElsewhere(const juce::File& patchFile) const;

    const SharedFiles sharedFiles;

    static juce::CriticalSection claimLock;

    static std::map<const PatchFiles*, juce::File> destinations;

    TreeWatcher patchWatcher { *this, patch };
};

}
