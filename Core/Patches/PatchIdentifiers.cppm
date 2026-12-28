export module JuceKit.Core:PatchIdentifiers;

import "JuceKit/JuceProcessor.h";

/*
    PatchIdentifiers defines how a saved plugin state identifies its patch. The display name labels
    the patch in the window. The full path distinguishes files with the same name in different
    folders. The file version says which contents of that file the state last read or wrote, and
    the edit mark whether the state holds edits made after them, so a song reopened later can tell
    a file another song has replaced from its own.
*/

export namespace JuceKit
{

class PatchIdentifiers
{
public:

    static const juce::Identifier Patch;
    static const juce::Identifier PatchName;
    static const juce::Identifier PatchFile;

    static const juce::Identifier FileVersion;
    static const juce::Identifier EditedSinceSave;
};

}
