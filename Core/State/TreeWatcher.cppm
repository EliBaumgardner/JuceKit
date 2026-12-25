export module JuceKit.Core:TreeWatcher;

import "JuceKit/JuceProcessor.h";

/*
    TreeWatcher keeps a listener registered with a JUCE ValueTree for the lifetime of the watcher.
    It follows the watched variable when that variable is assigned another tree. Declare it after
    the tree and listener so it can disconnect them before either is destroyed.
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
