export module JuceKit.Core:StateCopy;

import "JuceKit/JuceProcessor.h";
import std;

/*
    StateCopy keeps a complete document ready for a host that requests a save from outside the
    message thread. Only the message thread builds the copy from editable state. If edits are
    pending, the saving thread requests a refresh and waits briefly. If the refresh takes too long,
    the host can receive the previous version and miss the latest edit.
*/

export namespace JuceKit
{

class StateCopy : public juce::AsyncUpdater, public juce::ValueTree::Listener, private juce::Timer
{
public:

    StateCopy ();
    ~StateCopy() override;

    void handleAsyncUpdate() override;

    void valueTreePropertyChanged  (juce::ValueTree& tree, const juce::Identifier& property)    override;
    void valueTreeChildAdded       (juce::ValueTree& parent, juce::ValueTree& child)            override;
    void valueTreeChildRemoved     (juce::ValueTree& parent, juce::ValueTree& child, int index) override;
    void valueTreeChildOrderChanged(juce::ValueTree& parent, int oldIndex, int newIndex)        override;

    [[nodiscard]] juce::ValueTree copyForOtherThread();

    static constexpr int settleMs      = 250;
    static constexpr int refreshWaitMs = 250;

    std::function<juce::ValueTree()> buildState;

    std::atomic<std::uint64_t> changes       { 0 };
    std::atomic<std::uint64_t> copiedChanges { 0 };

private:

    void timerCallback() override;

    juce::CriticalSection lock;

    juce::ValueTree latest;

    juce::WaitableEvent refreshed;

    std::uint64_t changesAtLastTick = 0;
};

}
