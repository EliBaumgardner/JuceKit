export module JuceKit.Core:TemporaryFolder;

import "JuceKit/JuceProcessor.h";

/*
    TemporaryFolder gives a test its own directory and removes the contents when the fixture is
    destroyed. Tests can use the same file names in parallel without reading or overwriting one
    another's files.
*/

export namespace JuceKit
{

struct TemporaryFolder
{
    explicit TemporaryFolder(const juce::String& name = "JuceKitTests");
    ~TemporaryFolder();

    TemporaryFolder           (const TemporaryFolder&) = delete;
    TemporaryFolder& operator=(const TemporaryFolder&) = delete;

    juce::File folder;
};

}
