export module JuceKit.Core:PatchIdentifiers;

import "JuceKit/JuceProcessor.h";

/*
    PatchIdentifiers defines how a saved plugin state identifies its patch. The display name labels
    the patch in the window. The full path distinguishes files with the same name in different
    folders.
*/

export namespace JuceKit
{

class PatchIdentifiers
{
public:

    static const juce::Identifier Patch;
    static const juce::Identifier PatchName;
    static const juce::Identifier PatchFile;
};

}
