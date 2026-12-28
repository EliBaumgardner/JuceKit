module JuceKit.Core;

namespace JuceKit
{

juce::File PatchFiles::musicFolder        = juce::File::getSpecialLocation(juce::File::userMusicDirectory);
juce::File PatchFiles::applicationSupport = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Application Support");

const juce::String PatchFiles::untitledName = "Untitled";

juce::CriticalSection PatchFiles::claimLock;

std::map<const PatchFiles*, juce::File> PatchFiles::destinations;

PatchFiles::PatchFiles(const juce::String& pluginName, const juce::String& patchExtension, SharedFiles sharedFiles)
    : pluginName    (pluginName),
      patchExtension(patchExtension),
      sharedFiles   (sharedFiles)
{

    recentPatches.listFile = settingsFolder.getChildFile("Recent Patches.txt");
    unsavedChanges.record  = patch;

    startUntitledPatch();
}

PatchFiles::~PatchFiles()
{

    const juce::ScopedLock lock(claimLock);

    destinations.erase(this);
}

juce::File PatchFiles::claimUntitledPatch() const
{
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

PatchFiles::WriteResult PatchFiles::write(const juce::MemoryBlock& state, Replacing replacing)
{
    const juce::File patchFile = currentFile();

    const juce::String knownVersion = patch[PatchIdentifiers::FileVersion].toString();

    juce::MemoryBlock bytesOnDisk;

    if (! patchFile.hasFileExtension(patchExtension) || patchFile.isSymbolicLink()
        || patchFile.getParentDirectory().createDirectory().failed()) {
        return WriteResult::Failed;
    }

    const bool holdsAnotherVersion = patchFile.loadFileAsData(bytesOnDisk) && versionOf(bytesOnDisk) != knownVersion;

    if (replacing == Replacing::KnownVersion && holdsAnotherVersion) {
        return WriteResult::ChangedOnDisk;
    }

    if (! replaceFile(patchFile, state)) {
        return WriteResult::Failed;
    }

    const juce::String writtenVersion = versionOf(state);

    patch.setProperty(PatchIdentifiers::FileVersion, writtenVersion, nullptr);

    unsavedChanges.setHasChanges(false);

    recentPatches.record(patchFile);

    return WriteResult::Written;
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

void PatchFiles::finishRestore(const juce::ValueTree& restoredPatch, const juce::String& stateVersion)
{
    const juce::File patchFile = currentFile();

    const juce::String savedVersion = restoredPatch[PatchIdentifiers::FileVersion].toString();

    const bool versionIsKnown  = restoredPatch.hasProperty(PatchIdentifiers::FileVersion);
    const bool editedSinceSave = restoredPatch[PatchIdentifiers::EditedSinceSave];

    juce::String knownVersion = savedVersion;

    juce::MemoryBlock bytesOnDisk;

    const bool hasFile = patchFile.loadFileAsData(bytesOnDisk);

    const juce::String diskVersion = versionOf(bytesOnDisk);

    const bool stateIsTheFile      = hasFile && stateVersion == diskVersion;
    const bool holdsAnotherVersion = versionIsKnown && savedVersion != diskVersion;
    const bool holdsUnsavedWork    = hasFile && ! stateIsTheFile && (editedSinceSave || holdsAnotherVersion);

    if (stateIsTheFile) {
        knownVersion = diskVersion;
    }

    patch.setProperty(PatchIdentifiers::FileVersion, knownVersion, nullptr);

    unsavedChanges.setHasChanges(holdsUnsavedWork);
}

void PatchFiles::adopt(const juce::File& patchFile, const juce::MemoryBlock& bytes)
{
    const juce::String readVersion = versionOf(bytes);

    setCurrentFile(patchFile);

    patch.setProperty(PatchIdentifiers::FileVersion, readVersion, nullptr);

    unsavedChanges.setHasChanges(false);

    recentPatches.record(patchFile);
}

void PatchFiles::startUntitledPatch()
{
    const juce::File untitledPatch = claimUntitledPatch();

    patchFolder.createDirectory();

    setCurrentFile(untitledPatch);

    patch.setProperty(PatchIdentifiers::FileVersion, juce::String(), nullptr);
}

void PatchFiles::setCurrentFile(const juce::File& patchFile)
{
    const juce::String name = patchFile.getFileNameWithoutExtension();
    const juce::String path = patchFile.getFullPathName();

    patch.setProperty(PatchIdentifiers::PatchName, name, nullptr);
    patch.setProperty(PatchIdentifiers::PatchFile, path, nullptr);
}

juce::String PatchFiles::versionOf(const juce::MemoryBlock& bytes)
{
    constexpr std::uint64_t fnvOffsetBasis = 14695981039346656037ull;
    constexpr std::uint64_t fnvPrime       = 1099511628211ull;

    std::uint64_t hash = fnvOffsetBasis;

    for (const char byte : bytes) {
        const std::uint8_t unsignedByte = static_cast<std::uint8_t>(byte);

        hash ^= unsignedByte;
        hash *= fnvPrime;
    }

    return juce::String::toHexString(hash);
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
