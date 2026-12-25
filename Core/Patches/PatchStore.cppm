export module JuceKit.Core:PatchStore;

import "JuceKit/JuceProcessor.h";

/*
    PatchStore defines how a plugin saves, loads and clears a patch. The processor knows the file
    format, so it checks the data before replacing the current settings. loadPatchData returns an
    empty string on success. On failure it returns an explanation and leaves the current patch
    intact so the user can recover without losing work.
*/

export namespace JuceKit
{

class PatchStore
{
public:

    virtual ~PatchStore() = default;

    [[nodiscard]] virtual juce::String loadPatchData(const juce::MemoryBlock& data) = 0;
    [[nodiscard]] virtual bool         savePatchFile() = 0;

    virtual void clearState() = 0;
};

}
