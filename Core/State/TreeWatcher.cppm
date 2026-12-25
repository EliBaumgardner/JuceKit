export module JuceKit.Core:TreeWatcher;

import "JuceKit/JuceProcessor.h";

/*
    TreeWatcher notifies a listener when values in a JUCE ValueTree change. Assigning a different
    tree to the watched variable moves the listener to that tree. Declare the watcher after the
    tree and the objects its listener uses. C++ destroys members in reverse order, so the watcher
    disconnects the listener while those objects still exist.
*/

export namespace JuceKit
{

class TreeWatcher
{
public:

    TreeWatcher(juce::ValueTree::Listener& listener, juce::ValueTree& tree);
    ~TreeWatcher();

    TreeWatcher           (const TreeWatcher&) = delete;
    TreeWatcher& operator=(const TreeWatcher&) = delete;


private:

    juce::ValueTree::Listener& listener;

    juce::ValueTree& tree;
};

}
