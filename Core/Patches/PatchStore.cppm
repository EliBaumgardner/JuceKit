export module JuceKit.Core:PatchStore;

import "JuceKit/JuceProcessor.h";

import :PatchFiles;

/*
    PatchStore is the interface shared patch controls use to save, open or clear an application's
    document. The processor interprets the file contents. If it cannot load them, it must return a
    reason and leave the current work intact so the controls can explain the failure without losing
    edits. A load is given the file its bytes came from: the path stored inside a patch names it
    only when a host hands the bytes back, so a copied file opens as itself. A save says which
    file it may replace and reports a file that holds other contents than the patch last read or
    wrote, so the controls can ask before another patch's work is lost.
*/

export namespace JuceKit
{

class PatchStore
{
public:

    virtual ~PatchStore() = default;

    [[nodiscard]] virtual juce::String loadPatchData(const juce::MemoryBlock& data, const juce::File& file) = 0;

    [[nodiscard]] virtual PatchFiles::WriteResult savePatchFile(PatchFiles::Replacing replacing) = 0;

    virtual void clearState() = 0;
};

}
