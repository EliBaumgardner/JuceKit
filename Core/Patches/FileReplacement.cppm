export module JuceKit.Core:FileReplacement;

import "JuceKit/JuceProcessor.h";

/*
    replaceFile puts new contents into a file the user already relies on, such as a saved patch.
    The bytes go to a temporary file beside it, and the old file is replaced only once all of
    them are on disk. A full disk or a folder that refuses the write makes the call fail and
    leaves the old file as it was, so a caller that checks the result never counts a cut file
    as saved.
*/

export namespace JuceKit
{

[[nodiscard]] bool replaceFile(const juce::File& file, const juce::MemoryBlock& bytes);

}
