import "JuceKit/Catch2.h";
import "JuceKit/JuceProcessor.h";
import JuceKit.Core;
import std;

TEST_CASE("a file in a folder that refuses the write keeps its old bytes, and the replacement reports the failure", "[jucekit][patch]")
{
    JuceKit::TemporaryFolder temporary;

    const juce::File file = temporary.folder.getChildFile("Patch.txt");

    const juce::String oldText = "the saved patch";
    const juce::String newText = "the patch being saved";

    const juce::MemoryBlock oldBytes(oldText.toRawUTF8(), oldText.getNumBytesAsUTF8());
    const juce::MemoryBlock newBytes(newText.toRawUTF8(), newText.getNumBytesAsUTF8());

    REQUIRE(JuceKit::replaceFile(file, oldBytes));

    temporary.folder.setReadOnly(true);

    const bool replaced = JuceKit::replaceFile(file, newBytes);

    temporary.folder.setReadOnly(false);

    CHECK_FALSE(replaced);
    CHECK(file.loadFileAsString() == oldText);
}
