export module JuceKit.Core:PatchFiles;

import "JuceKit/JuceProcessor.h";
import std;

import :PatchIdentifiers;
import :RecentPatches;
import :TreeWatcher;
import :UnsavedChanges;

/*
    PatchFiles manages the file a plugin instance will write on its next save. Restoring two
    instances from a song can give both the same path. Even when the application allows users to
    share files deliberately, restore gives the second instance an unused untitled name to prevent
    an accidental overwrite.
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
