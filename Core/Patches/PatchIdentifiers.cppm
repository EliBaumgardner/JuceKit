export module JuceKit.Core:PatchIdentifiers;

import "JuceKit/JuceProcessor.h";

/*
    PatchIdentifiers defines the names of the saved fields that link the current plugin settings
    to a file. PatchName is the short name shown in the window. PatchFile stores the full path
    because the name alone does not say which folder contains the file.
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
