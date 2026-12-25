export module JuceKit.Core:PatchStore;

import "JuceKit/JuceProcessor.h";

/*
    PatchStore is the interface shared patch controls use to save, open or clear an application's
    document. The processor interprets the file contents. If it cannot load them, it must return a
    reason and leave the current work intact so the controls can explain the failure without losing
    edits.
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
