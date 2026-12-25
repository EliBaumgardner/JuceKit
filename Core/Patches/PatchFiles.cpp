module JuceKit.Core;

namespace JuceKit
{

juce::File PatchFiles::musicFolder        = juce::File::getSpecialLocation(juce::File::userMusicDirectory);
juce::File PatchFiles::applicationSupport = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Application Support");

juce::CriticalSection PatchFiles::claimLock;

std::map<const PatchFiles*, juce::File> PatchFiles::destinations;

PatchFiles::PatchFiles(const juce::String& pluginName, const juce::String& patchExtension, SharedFiles sharedFiles)
    : pluginName    (pluginName),
      patchExtension(patchExtension),
      sharedFiles   (sharedFiles)
{

    recentPatches.listFile = settingsFolder.getChildFile("Recent Patches.txt");

    startUntitledPatch();
}

PatchFiles::~PatchFiles()
{

    const juce::ScopedLock lock(claimLock);

    destinations.erase(this);
}

juce::File PatchFiles::claimUntitledPatch() const
{
    const juce::String untitledName = "Untitled";

    int untitledNumber = 1;

    juce::File untitledPatch = patchFolder.getChildFile(untitledName).withFileExtension(patchExtension);

    const juce::ScopedLock lock(claimLock);

    while (untitledPatch.exists() || isClaimedElsewhere(untitledPatch)) {
        ++untitledNumber;

        const juce::String numberedName = untitledName + " (" + juce::String(untitledNumber) + ")";

        untitledPatch = patchFolder.getChildFile(numberedName).withFileExtension(patchExtension);
    }

    destinations[this] = untitledPatch;

    return untitledPatch;
}

juce::File PatchFiles::currentFile() const
{
    const juce::String path = patch[PatchIdentifiers::PatchFile].toString();

    if (! juce::File::isAbsolutePath(path)) {
        return {};
    }

    return juce::File(path);
}

bool PatchFiles::isOpenElsewhere(const juce::File& patchFile) const
{
    return sharedFiles == SharedFiles::Refused && isClaimedElsewhere(patchFile);
}

bool PatchFiles::write(const juce::MemoryBlock& state)
{
    const juce::File patchFile = currentFile();

    if (! patchFile.hasFileExtension(patchExtension) || patchFile.isSymbolicLink()
        || patchFile.getParentDirectory().createDirectory().failed()) {
        return false;
    }

    if (! patchFile.replaceWithData(state.getData(), state.getSize())) {
        return false;
    }

    unsavedChanges.setHasChanges(false);

    recentPatches.record(patchFile);

    return true;
}

void PatchFiles::restore(const juce::ValueTree& restoredPatch)
{
    const juce::String path = restoredPatch[PatchIdentifiers::PatchFile].toString();

    juce::File destination;

    if (juce::File::isAbsolutePath(path)) {
        destination = juce::File(path);
    }

    const juce::ScopedLock lock(claimLock);

    if (destination.getParentDirectory() != patchFolder || ! destination.hasFileExtension(patchExtension)
        || destination.isSymbolicLink() || patchFolder.isSymbolicLink() || isClaimedElsewhere(destination)) {
        destination = claimUntitledPatch();
    }

    setCurrentFile(destination);
}

void PatchFiles::startUntitledPatch()
{
    const juce::File untitledPatch = claimUntitledPatch();

    patchFolder.createDirectory();

    setCurrentFile(untitledPatch);
}

void PatchFiles::setCurrentFile(const juce::File& patchFile)
{
    const juce::String name = patchFile.getFileNameWithoutExtension();
    const juce::String path = patchFile.getFullPathName();

    patch.setProperty(PatchIdentifiers::PatchName, name, nullptr);
    patch.setProperty(PatchIdentifiers::PatchFile, path, nullptr);
}

void PatchFiles::valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier& property)
{
    if (property != PatchIdentifiers::PatchFile) {
        return;
    }

    const juce::ScopedLock lock(claimLock);

    destinations[this] = currentFile();
}

bool PatchFiles::isClaimedElsewhere(const juce::File& patchFile) const
{
    const juce::ScopedLock lock(claimLock);

    return std::ranges::any_of(destinations, [this, &patchFile](const auto& claim) { return claim.first != this && claim.second == patchFile; });
}

}
