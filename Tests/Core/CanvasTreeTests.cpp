import "JuceKit/Catch2.h";
import "JuceKit/JuceProcessor.h";
import JuceKit.Core;
import std;

static juce::ValueTree makeNode(int id, const std::vector<int>& targetIds)
{
    juce::ValueTree node   { "Node" };
    juce::ValueTree arrows { JuceKit::CanvasIdentifiers::NodeChildrenIds };

    for (const int targetId : targetIds) {
        juce::ValueTree arrow { "Arrow" };

        JuceKit::CanvasTree::setId(arrow, targetId, JuceKit::Edit::untracked);

        arrows.appendChild(arrow, nullptr);
    }

    JuceKit::CanvasTree::setId(node, id, JuceKit::Edit::untracked);

    node.appendChild(arrows, nullptr);

    return node;
}

TEST_CASE("following arrows reaches every node once, even around a cycle", "[jucekit][canvas]")
{
    juce::ValueTree nodes { "Nodes" };

    const std::vector<int> everyTarget { 1, 2, 3 };

    const auto targetsOf = [&nodes](int id) { return JuceKit::CanvasTree::targetsOf(JuceKit::CanvasTree::withId(nodes, id)); };

    nodes.appendChild(makeNode(1, { 2, 3 }), nullptr);
    nodes.appendChild(makeNode(2, { 1 }), nullptr);
    nodes.appendChild(makeNode(3, { 2 }), nullptr);
    nodes.appendChild(makeNode(4, { 1 }), nullptr);

    CHECK(JuceKit::CanvasTree::reach({ 1 }, targetsOf) == everyTarget);
}

TEST_CASE("changes joined to an edit are undone with it, and a new edit is a step of its own", "[jucekit][state]")
{
    juce::UndoManager undoManager;

    juce::ValueTree tree { "Tree" };

    tree.setProperty("first", 1, JuceKit::Edit::begin(undoManager));
    tree.setProperty("second", 1, JuceKit::Edit::join(undoManager));
    tree.setProperty("third", 1, JuceKit::Edit::begin(undoManager));

    undoManager.undo();

    CHECK(tree.hasProperty("second"));

    CHECK_FALSE(tree.hasProperty("third"));

    undoManager.undo();

    CHECK_FALSE(tree.hasProperty("first"));
    CHECK_FALSE(tree.hasProperty("second"));
}
