import "JuceKit/Catch2.h";
import "JuceKit/JuceProcessor.h";
import JuceKit.Core;
import std;

int main(int argc, char* argv[])
{
    static JuceKit::AssertionLog assertionLog;

    juce::ScopedJuceInitialiser_GUI juceInitialiser;

    const JuceKit::TemporaryFolder storage;

    JuceKit::PatchFiles::musicFolder        = storage.folder.getChildFile("Music");
    JuceKit::PatchFiles::applicationSupport = storage.folder.getChildFile("Application Support");

    return Catch::Session().run(argc, argv);
}
