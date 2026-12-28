module JuceKit.Core;

import "JuceKit/JuceInterface.h";

namespace KitUI
{

NodeManager::NodeManager(EditCanvas& canvas) : canvas(canvas)
{
}

NodeManager::~NodeManager() = default;

CanvasNode* NodeManager::find(int nodeId) const
{
    const auto entry = nodes.find(nodeId);

    if (entry == nodes.end()) {
        return nullptr;
    }

    return entry->second.get();
}

CanvasNode* NodeManager::instantiateFromTree(const juce::ValueTree& nodeValueTree)
{
    jassert(nodeValueTree.isValid());

    const int nodeId = JuceKit::CanvasTree::idOf(nodeValueTree);

    std::unique_ptr<CanvasNode> node = canvas.makeNode(nodeValueTree);

    jassert(node);

    if (node == nullptr) {
        return nullptr;
    }

    CanvasNode* const createdNode = node.get();

    createdNode->nodeId        = nodeId;
    createdNode->nodeValueTree = nodeValueTree;
    createdNode->frameClock    = &canvas.frameClock;

    createdNode->onSelected = [this](CanvasNode* selectedNode, bool isSelected) {
        nodeSelectedListeners.call([selectedNode, isSelected](Listener& listener) { listener.nodeSelectionChanged(selectedNode, isSelected); });
    };

    canvas.nodeCreated(*createdNode);

    createdNode->setMouseCursor(juce::MouseCursor::ParentCursor);

    canvas.addAndMakeVisible(createdNode);

    nodes[nodeId] = std::move(node);

    setPosition(nodeId);

    return createdNode;
}

void NodeManager::add(int nodeId)
{
    const juce::ValueTree nodeChildTree = canvas.document.findNode(nodeId);

    jassert(nodeChildTree.isValid());

    CanvasNode* const childNode = instantiateFromTree(nodeChildTree);

    if (childNode == nullptr) {
        return;
    }

    connectIncomingArrows(nodeId, childNode);
    connectOutgoingArrows(nodeChildTree, childNode);

    canvas.arrowManager.rebuildDanglingForNode(nodeId);

    canvas.nodeAdded(*childNode);
}

void NodeManager::remove(int nodeId)
{
    CanvasNode* const node = find(nodeId);

    if (node == nullptr) {
        return;
    }

    if (node->isSelected) {
        node->setSelectVisual(false);
    }

    canvas.nodeRemoving(*node);

    canvas.arrowManager.removeForNode(node);
    canvas.removeChildComponent(node);
    nodes.erase(nodeId);
}

void NodeManager::clear()
{
    clearAll();

    for (auto& [nodeId, node] : nodes) {
        canvas.removeChildComponent(node.get());
    }

    nodes.clear();
}

void NodeManager::setPosition(int nodeId)
{
    CanvasNode* const     node     = find(nodeId);
    const juce::ValueTree nodeTree = canvas.document.findNode(nodeId);

    if (node == nullptr || ! nodeTree.isValid()) {
        return;
    }

    const juce::Point<int> position = canvas.drawnPosition(nodeTree);

    node->setBounds(node->getBoundsAt(position));

    canvas.arrowManager.refreshFor(node);
}

void NodeManager::selectAll() const
{
    for (auto& [nodeId, node] : nodes) {
        if (node->isVisible() && ! node->isSelected) {
            node->setSelectVisual(true);
        }
    }
}

void NodeManager::clearAll() const
{
    for (auto& [nodeId, node] : nodes) {
        if (node->isSelected) {
            node->setSelectVisual(false);
        }
    }
}

void NodeManager::deselectAllExcept(const CanvasNode& keptNode) const
{
    for (auto& [nodeId, node] : nodes) {
        if (node.get() != &keptNode && node->isSelected) {
            node->setSelectVisual(false);
        }
    }
}

void NodeManager::connectIncomingArrows(int nodeId, CanvasNode* node)
{
    const juce::ValueTree nodeMapTree = canvas.document.nodes;

    for (int parentIndex = 0; parentIndex < nodeMapTree.getNumChildren(); ++parentIndex) {
        const juce::ValueTree parentTree        = nodeMapTree.getChild(parentIndex);
        const juce::ValueTree parentChildrenIds = JuceKit::CanvasTree::arrowsOf(parentTree);

        if (! JuceKit::CanvasTree::withId(parentChildrenIds, nodeId).isValid()) {
            continue;
        }

        const int parentNodeId = JuceKit::CanvasTree::idOf(parentTree);

        CanvasNode* const parentNode = find(parentNodeId);

        if (parentNode == nullptr || parentNodeId == nodeId) {
            continue;
        }

        canvas.arrowManager.connectParentToChild(parentNode, node);
    }
}

void NodeManager::connectOutgoingArrows(const juce::ValueTree& nodeValueTree, CanvasNode* node)
{
    const int nodeId = JuceKit::CanvasTree::idOf(nodeValueTree);

    const juce::ValueTree nodeChildrenIds = JuceKit::CanvasTree::arrowsOf(nodeValueTree);

    for (int childIndex = 0; childIndex < nodeChildrenIds.getNumChildren(); ++childIndex) {
        const int childNodeId = JuceKit::CanvasTree::idOf(nodeChildrenIds.getChild(childIndex));

        CanvasNode* const childNode = find(childNodeId);

        if (childNode == nullptr || childNodeId == nodeId) {
            continue;
        }

        canvas.arrowManager.connectParentToChild(node, childNode);
    }
}

}
