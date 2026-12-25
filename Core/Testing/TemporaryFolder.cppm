export module JuceKit.Core:TemporaryFolder;

import "JuceKit/JuceProcessor.h";

/*
    TemporaryFolder creates a separate temporary directory for each test. Tests running at the
    same time can use identical file names without overwriting one another. Destroying the object
    removes the directory and its contents, so copy out any files needed afterwards.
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
