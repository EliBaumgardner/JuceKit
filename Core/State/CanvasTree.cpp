module JuceKit.Core;

namespace JuceKit
{


int CanvasTree::idOf(const juce::ValueTree& nodeOrArrow)
{
    return nodeOrArrow.getProperty(CanvasIdentifiers::Id);
}

juce::Point<int> CanvasTree::positionOf(const juce::ValueTree& node)
{
    return { node.getProperty(CanvasIdentifiers::XPosition), node.getProperty(CanvasIdentifiers::YPosition) };
}

juce::Point<int> CanvasTree::tipOf(const juce::ValueTree& danglingArrow)
{
    return { danglingArrow.getProperty(CanvasIdentifiers::ArrowTipX), danglingArrow.getProperty(CanvasIdentifiers::ArrowTipY) };
}

juce::ValueTree CanvasTree::arrowsOf(const juce::ValueTree& node)
{
    return node.getChildWithName(CanvasIdentifiers::NodeChildrenIds);
}

juce::ValueTree CanvasTree::danglingArrowsOf(const juce::ValueTree& node)
{
    return node.getChildWithName(CanvasIdentifiers::DanglingArrows);
}

juce::ValueTree CanvasTree::startOf(const juce::ValueTree& arrow)
{
    return arrow.getParent().getParent();
}

juce::ValueTree CanvasTree::withId(const juce::ValueTree& nodesOrArrows, int id)
{
    return nodesOrArrows.getChildWithProperty(CanvasIdentifiers::Id, id);
}

juce::ValueTree CanvasTree::arrowTo(const juce::ValueTree& node, int targetId)
{
    return withId(arrowsOf(node), targetId);
}

std::vector<int> CanvasTree::idsIn(const juce::ValueTree& nodesOrArrows)
{
    std::vector<int> ids;

    for (const juce::ValueTree& entry : nodesOrArrows) {
        ids.push_back(idOf(entry));
    }

    return ids;
}

std::vector<int> CanvasTree::targetsOf(const juce::ValueTree& node)
{
    return idsIn(arrowsOf(node));
}

std::vector<int> CanvasTree::reach(const std::vector<int>& startIds, const std::function<std::vector<int>(int)>& nextIds)
{
    std::unordered_set<int> seen(startIds.begin(), startIds.end());

    std::vector<int> reached = startIds;
    std::vector<int> pending = startIds;

    while (! pending.empty()) {
        const int id = pending.back();

        pending.pop_back();

        for (const int nextId : nextIds(id)) {
            if (seen.insert(nextId).second) {
                reached.push_back(nextId);
                pending.push_back(nextId);
            }
        }
    }

    return reached;
}

void CanvasTree::setId(juce::ValueTree nodeOrArrow, int id, Edit edit)
{
    nodeOrArrow.setProperty(CanvasIdentifiers::Id, id, edit);
}

void CanvasTree::setPosition(juce::ValueTree node, juce::Point<int> position, Edit edit)
{
    node.setProperty(CanvasIdentifiers::XPosition, position.x, edit);
    node.setProperty(CanvasIdentifiers::YPosition, position.y, edit);
}

void CanvasTree::setTip(juce::ValueTree danglingArrow, juce::Point<int> tip, Edit edit)
{
    danglingArrow.setProperty(CanvasIdentifiers::ArrowTipX, tip.x, edit);
    danglingArrow.setProperty(CanvasIdentifiers::ArrowTipY, tip.y, edit);
}

void CanvasTree::addDanglingArrow(juce::ValueTree node, const juce::ValueTree& danglingArrow, Edit edit)
{
    juce::ValueTree arrows = danglingArrowsOf(node);

    if (! arrows.isValid()) {
        arrows = juce::ValueTree(CanvasIdentifiers::DanglingArrows);

        node.appendChild(arrows, edit);
    }

    arrows.appendChild(danglingArrow, edit);
}


}
