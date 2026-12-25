import "JuceKit/Catch2.h";
import "JuceKit/JuceProcessor.h";
import JuceKit.Core;
import std;

struct RecordingListener : juce::ValueTree::Listener
{
    void valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& property) override { heard.push_back(tree[property]); }

    std::vector<int> heard;
};

TEST_CASE("a tree watcher follows the tree its variable holds and stops when it is destroyed", "[jucekit][state]")
{
    juce::ValueTree first   { "First" };
    juce::ValueTree second  { "Second" };
    juce::ValueTree watched { first };

    RecordingListener listener;

    const std::vector<int> expected { 1, 3 };

    {
        const JuceKit::TreeWatcher watcher { listener, watched };

        first.setProperty("value", 1, nullptr);

        watched = second;

        first .setProperty("value", 2, nullptr);
        second.setProperty("value", 3, nullptr);
    }

    second.setProperty("value", 4, nullptr);

    CHECK(listener.heard == expected);
}
