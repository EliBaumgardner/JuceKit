import "JuceKit/Catch2.h";
import "JuceKit/JuceProcessor.h";
import JuceKit.Core;
import std;

TEST_CASE("a save over a file that holds another patch reports it and leaves the file, and a save told to replace any version writes", "[jucekit][patch]")
{
    JuceKit::TemporaryFolder temporary;

    JuceKit::PatchFiles files("JuceKitTests", ".kitpatch", JuceKit::PatchFiles::SharedFiles::Refused);

    const juce::File patchFile = temporary.folder.getChildFile("Song.kitpatch");

    const juce::String otherPatch = "another song's patch";
    const juce::String ownPatch   = "this song's patch";

    const juce::MemoryBlock ownBytes(ownPatch.toRawUTF8(), ownPatch.getNumBytesAsUTF8());

    files.patchFolder            = temporary.folder;
    files.recentPatches.listFile = temporary.folder.getChildFile("Recent Patches.txt");

    files.setCurrentFile(patchFile);

    REQUIRE(patchFile.replaceWithText(otherPatch));

    const JuceKit::PatchFiles::WriteResult asked = files.write(ownBytes, JuceKit::PatchFiles::Replacing::KnownVersion);

    const juce::String textAfterAsking = patchFile.loadFileAsString();

    const JuceKit::PatchFiles::WriteResult replaced = files.write(ownBytes, JuceKit::PatchFiles::Replacing::AnyVersion);
    const JuceKit::PatchFiles::WriteResult again    = files.write(ownBytes, JuceKit::PatchFiles::Replacing::KnownVersion);

    CHECK(asked == JuceKit::PatchFiles::WriteResult::ChangedOnDisk);
    CHECK(textAfterAsking == otherPatch);
    CHECK(replaced == JuceKit::PatchFiles::WriteResult::Written);
    CHECK(again == JuceKit::PatchFiles::WriteResult::Written);
    CHECK(patchFile.loadFileAsString() == ownPatch);
}

TEST_CASE("a save into a folder that refuses the write reports the failure, keeps the saved file and leaves the patch marked as changed", "[jucekit][patch]")
{
    JuceKit::TemporaryFolder temporary;

    JuceKit::PatchFiles files("JuceKitTests", ".kitpatch", JuceKit::PatchFiles::SharedFiles::Refused);

    const juce::File patchFile = temporary.folder.getChildFile("Song.kitpatch");

    const juce::String savedPatch = "the saved patch";
    const juce::String laterPatch = "the patch after an edit";

    const juce::MemoryBlock savedBytes(savedPatch.toRawUTF8(), savedPatch.getNumBytesAsUTF8());
    const juce::MemoryBlock laterBytes(laterPatch.toRawUTF8(), laterPatch.getNumBytesAsUTF8());

    files.patchFolder            = temporary.folder;
    files.recentPatches.listFile = temporary.folder.getChildFile("Recent Patches.txt");

    files.setCurrentFile(patchFile);

    REQUIRE(files.write(savedBytes, JuceKit::PatchFiles::Replacing::AnyVersion) == JuceKit::PatchFiles::WriteResult::Written);

    files.unsavedChanges.setHasChanges(true);

    temporary.folder.setReadOnly(true);

    const JuceKit::PatchFiles::WriteResult refused = files.write(laterBytes, JuceKit::PatchFiles::Replacing::KnownVersion);

    temporary.folder.setReadOnly(false);

    CHECK(refused == JuceKit::PatchFiles::WriteResult::Failed);
    CHECK(patchFile.loadFileAsString() == savedPatch);
    CHECK(files.unsavedChanges.hasChanges.load());
    CHECK(files.write(laterBytes, JuceKit::PatchFiles::Replacing::KnownVersion) == JuceKit::PatchFiles::WriteResult::Written);
}
