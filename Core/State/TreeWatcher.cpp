module JuceKit.Core;

namespace JuceKit
{

TreeWatcher::TreeWatcher(juce::ValueTree::Listener& listener, juce::ValueTree& tree)
    : listener(listener),
      tree    (tree)
{
    tree.addListener(&listener);
}

TreeWatcher::~TreeWatcher()
{
    tree.removeListener(&listener);
}


}
