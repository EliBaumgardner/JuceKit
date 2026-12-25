module JuceKit.Core;

namespace JuceKit
{

TemporaryFolder::TemporaryFolder(const juce::String& name)
{
    const juce::String uniqueName = name + "-" + juce::Uuid().toString();

    folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile(uniqueName);

    folder.createDirectory();
}

TemporaryFolder::~TemporaryFolder()
{
    folder.deleteRecursively();
}

}
