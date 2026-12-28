module JuceKit.Core;

namespace KitUI
{

NodeGestures::NodeGestures(EditCanvas& canvas, CanvasDocument& document)
    : canvas     (canvas),
      document   (document),
      undoManager(document.undoManager)
{
}

void NodeGestures::createRootNode(juce::Point<float> clickPoint)
{
    undoManager.beginNewTransaction();

    document.addRootNode(clickPoint.roundToInt());
}

void NodeGestures::respondToDrag(CanvasNode& node, juce::Point<int> cursor, const juce::ModifierKeys& mods)
{
    const int nodeId = node.nodeId;

    if ((! mods.isShiftDown() || ! document.growFrom(nodeId).has_value()) && ! draggedNodeTree.isValid()) {
        handleNodeDrag(nodeId, cursor);
        return;
    }

    if (isDragStart) {
        isDragStart = false;

        handleNodeDragStart(nodeId, cursor, mods);
        return;
    }

    if (draggedNodeTree.isValid()) {
        document.moveNode(draggedNodeTree, snapToGrid(cursor, draggedNodeTree));

        checkRootNodeSnap(cursor);
    }
}

void NodeGestures::finishDrag()
{
    if (snapTargetRoot != nullptr) {
        connectDraggedNodeToRoot();
    }
    else if (draggedNodeTree.isValid()) {
        const int draggedNodeId = JuceKit::CanvasTree::idOf(draggedNodeTree);

        canvas.arrowManager.triggerSnapForNode(draggedNodeId);
    }

    draggedNodeTree  = juce::ValueTree();
    isDragStart      = true;
    snapTargetRoot   = nullptr;
    snapSourceNodeId = std::nullopt;

    canvas.hideGrid();

    canvas.arrowManager.endNodeDrag();
}

void NodeGestures::dragArrowHead(juce::Point<int> cursor)
{
    if (arrowHeadNode == nullptr) {
        return;
    }

    handleNodeDrag(arrowHeadNode->nodeId, cursor);
}

void NodeGestures::finishArrowHeadDrag()
{
    const CanvasNode* const headNode = arrowHeadNode;

    arrowHeadNode = nullptr;
    isDragStart   = true;

    canvas.hideGrid();

    canvas.arrowManager.endNodeDrag();

    if (headNode == nullptr) {
        return;
    }

    canvas.arrowManager.triggerSnapForNode(headNode->nodeId);
}

void NodeGestures::handleNodeDrag(int nodeId, juce::Point<int> cursor)
{
    const juce::ValueTree nodeTree = document.findNode(nodeId);

    if (isDragStart) {
        isDragStart = false;

        canvas.arrowManager.beginNodeDrag();

        undoManager.beginNewTransaction();

        canvas.showGrid();
    }

    document.moveNode(nodeTree, snapToGrid(cursor, nodeTree));
}

void NodeGestures::handleNodeDragStart(int nodeId, juce::Point<int> cursor, const juce::ModifierKeys& mods)
{
    const std::optional<int> growthNodeId = document.growFrom(nodeId);

    CanvasNode* parentNode = nullptr;

    int parentNodeId = 0;

    if (! growthNodeId.has_value()) {
        return;
    }

    parentNodeId = *growthNodeId;
    parentNode   = canvas.nodeManager.find(parentNodeId);

    if (parentNode == nullptr) {
        return;
    }

    undoManager.beginNewTransaction();

    canvas.showGrid();

    canvas.arrowManager.beginNodeDrag();

    const juce::Point<int> parentPosition = JuceKit::CanvasTree::positionOf(parentNode->nodeValueTree);
    const juce::Point<int> parentCentre   = parentNode->getNodeCentre();
    const juce::Point<int> childPosition  = cursor + parentPosition - parentCentre;

    snapSourceNodeId = parentNodeId;
    draggedNodeTree  = document.addChildNode(parentNodeId, childPosition, mods);

    if (draggedNodeTree.isValid() && onChildCreated != nullptr) {
        onChildCreated(parentNodeId, draggedNodeTree);
    }
}

void NodeGestures::checkRootNodeSnap(juce::Point<int> canvasPoint)
{
    if (! snapSourceNodeId.has_value() || ! draggedNodeTree.isValid()) {
        return;
    }

    CanvasNode* const sourceNode  = canvas.nodeManager.find(*snapSourceNodeId);
    CanvasNode*       nearestRoot = canvas.hitTester.rootNear(canvasPoint.toFloat(), rootSnapThreshold, *snapSourceNodeId);

    if (sourceNode == nullptr) {
        return;
    }

    if (nearestRoot != nullptr && ! document.canConnect(*sourceNode, *nearestRoot)) {
        nearestRoot = nullptr;
    }

    if (nearestRoot != nullptr) {
        if (snapTargetRoot != nearestRoot) {
            snapTargetRoot = nearestRoot;

            setDraggedNodeVisible(false);

            canvas.arrowManager.showSnapGhost(sourceNode, nearestRoot);
        }
    }
    else if (snapTargetRoot != nullptr) {
        snapTargetRoot = nullptr;

        setDraggedNodeVisible(true);

        canvas.arrowManager.hideSnapGhost();
    }
}

void NodeGestures::setDraggedNodeVisible(bool shouldBeVisible)
{
    const int draggedId = JuceKit::CanvasTree::idOf(draggedNodeTree);

    CanvasNode* const draggedNode = canvas.nodeManager.find(draggedId);

    if (draggedNode == nullptr) {
        return;
    }

    draggedNode->setVisible(shouldBeVisible);

    if (! snapSourceNodeId.has_value()) {
        return;
    }

    CanvasNode* const sourceNode = canvas.nodeManager.find(*snapSourceNodeId);

    if (sourceNode == nullptr) {
        return;
    }

    auto arrowIt = sourceNode->nodeArrows.find(draggedId);

    if (arrowIt != sourceNode->nodeArrows.end()) {
        arrowIt->second->setVisible(shouldBeVisible);
    }
}

void NodeGestures::connectDraggedNodeToRoot()
{
    const int rootNodeId    = snapTargetRoot->nodeId;
    const int parentNodeId  = *snapSourceNodeId;
    const int draggedNodeId = JuceKit::CanvasTree::idOf(draggedNodeTree);

    canvas.arrowManager.hideSnapGhost();

    snapTargetRoot   = nullptr;
    snapSourceNodeId = std::nullopt;

    undoManager.undo();

    canvas.cancelPendingUpdatesFor(draggedNodeId);

    undoManager.beginNewTransaction();

    document.connect(parentNodeId, rootNodeId, CanvasDocument::ConnectionGesture::NodeOntoRoot);

    canvas.arrowManager.connectWithSnapAnimation(parentNodeId, rootNodeId);
}

juce::Point<int> NodeGestures::snapToGrid(juce::Point<int> position, const juce::ValueTree& nodeTree) const
{
    const juce::Point<int> storedPosition = JuceKit::CanvasTree::positionOf(nodeTree);

    return canvas.snapPointToGrid(position - (canvas.drawnPosition(nodeTree) - storedPosition));
}

}
